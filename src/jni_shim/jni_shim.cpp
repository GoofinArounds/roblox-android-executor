#include "jni_shim.h"

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

namespace ls {

namespace {

JavaVM g_host_vm;
JNIInvokeInterface_ g_host_invoke;
JNINativeInterface_ g_host_native;

// Phase 1.11: ART hands each attached native thread its own JNIEnv_ wrapper.
//   The library's env installer (sub_1fa90eb) stores the previous
//   env->functions in a thread-local slot and replaces env->functions with a
//   per-thread proxy table whose slot 228 is its own ExceptionCheck wrapper
//   (sub_1fa9f74). With one shared wrapper (the Phase 1 single-slot stand-in),
//   thread B saved thread A's proxy table as its "original", so the wrapper
//   delegated to another proxy's slot 228 and re-entered itself until the
//   stack guard was hit. One wrapper per thread keeps each thread's saved
//   original table pointing at the host table.
JNIEnv_* host_env() {
    thread_local JNIEnv_ env = [] {
        JNIEnv_ e{};
        e.functions = &g_host_native;
        return e;
    }();
    return &env;
}

// Phase 1.11: one pending throwable per attached thread, matching the JNI
//   contract (ExceptionOccurred/ExceptionClear/ExceptionCheck are per-thread).
thread_local jthrowable g_pending_exception = nullptr;
// Distinct from kObjectToken (0x73000000) so a thrown mock never aliases the
// driver's shared receiver.
constexpr uintptr_t kThrowableToken = 0x73000001ull;

// Phase 1.9 class provider: interned class-reference tokens. These are opaque
// JNI handles, never host pointers; the shim never dereferences them. One
// stable token per class name keeps IsSameObject/GetObjectClass consistent.
constexpr uintptr_t kClassTokenBase = 0x70000000ull;
constexpr uintptr_t kClassTokenLimit = kClassTokenBase + 0x100000ull;

std::mutex& token_mutex() {
    static std::mutex m;
    return m;
}

std::unordered_map<std::string, uintptr_t>& class_tokens() {
    static std::unordered_map<std::string, uintptr_t> m;
    return m;
}

std::vector<std::string>& class_names() {
    static std::vector<std::string> v;
    return v;
}

uintptr_t intern_class(const char* name) {
    const std::string key = (name != nullptr) ? name : "";
    std::lock_guard<std::mutex> lock(token_mutex());
    auto& map = class_tokens();
    const auto it = map.find(key);
    if (it != map.end()) {
        return it->second;
    }
    auto& names = class_names();
    const uintptr_t token = kClassTokenBase + (names.size() + 1) * 0x10ull;
    names.push_back(key);
    map.emplace(key, token);
    return token;
}

bool is_class_token(uintptr_t v) {
    return v >= kClassTokenBase && v < kClassTokenLimit;
}

// Phase 1.9 member-ID provider: interned method/field tokens. A method token
// records the declaring class, name and signature so later rounds can dispatch
// Call*Method by name instead of dereferencing the token as a host pointer.
constexpr uintptr_t kMethodTokenBase = 0x71000000ull;
constexpr uintptr_t kFieldTokenBase = 0x72000000ull;
constexpr uintptr_t kObjectToken = 0x73000000ull;
constexpr uintptr_t kMemberTokenLimit = 0x73000000ull;
constexpr uintptr_t kStringTokenBase = 0x74000000ull;

enum class MemberKind : int { Method = 0, StaticMethod = 1, Field = 2, StaticField = 3 };

struct MemberDesc {
    MemberKind kind;
    uintptr_t clazz;
    std::string name;
    std::string sig;
};

// Phase 1.9 string provider: interned jstring tokens. The backing strings live
// in a node-based map so c_str() pointers stay valid while the program runs.
std::unordered_map<uintptr_t, std::string>& string_storage() {
    static std::unordered_map<uintptr_t, std::string> m;
    return m;
}

std::unordered_map<std::string, uintptr_t>& string_tokens() {
    static std::unordered_map<std::string, uintptr_t> m;
    return m;
}

uintptr_t intern_string(const char* s) {
    const std::string key = (s != nullptr) ? s : "";
    std::lock_guard<std::mutex> lock(token_mutex());
    auto& ids = string_tokens();
    const auto it = ids.find(key);
    if (it != ids.end()) {
        return it->second;
    }
    auto& store = string_storage();
    const uintptr_t token = kStringTokenBase + (store.size() + 1) * 0x10ull;
    store.emplace(token, key);
    ids.emplace(key, token);
    return token;
}

const std::string* string_from_token(uintptr_t v) {
    std::lock_guard<std::mutex> lock(token_mutex());
    auto& store = string_storage();
    const auto it = store.find(v);
    return (it != store.end()) ? &it->second : nullptr;
}

// Phase 1.10 Path B: a native entry point registered through
// JNIEnv::RegisterNatives. The driver can resolve these by Java name when the
// library does not export a matching Java_* symbol (Path A).
struct JNINativeMethodRecord {
    const char* name;
    const char* signature;
    void* fnPtr;
};

std::unordered_map<std::string, void*>& registered_natives() {
    static std::unordered_map<std::string, void*> m;
    return m;
}

std::unordered_map<std::string, uintptr_t>& member_tokens() {
    static std::unordered_map<std::string, uintptr_t> m;
    return m;
}

std::vector<MemberDesc>& member_table() {
    static std::vector<MemberDesc> v;
    return v;
}

std::string member_key(MemberKind kind, uintptr_t clazz, const char* name, const char* sig) {
    std::string key = std::to_string(static_cast<int>(kind));
    key += '|';
    key += std::to_string(clazz);
    key += '|';
    key += (name != nullptr) ? name : "";
    key += '|';
    key += (sig != nullptr) ? sig : "";
    return key;
}

uintptr_t intern_member(MemberKind kind, uintptr_t clazz, const char* name, const char* sig) {
    const std::string key = member_key(kind, clazz, name, sig);
    std::lock_guard<std::mutex> lock(token_mutex());
    auto& map = member_tokens();
    const auto it = map.find(key);
    if (it != map.end()) {
        return it->second;
    }
    auto& table = member_table();
    const bool field = (kind == MemberKind::Field || kind == MemberKind::StaticField);
    const uintptr_t token =
        (field ? kFieldTokenBase : kMethodTokenBase) + (table.size() + 1) * 0x10ull;
    table.push_back(MemberDesc{kind, clazz, (name != nullptr) ? name : "",
                               (sig != nullptr) ? sig : ""});
    map.emplace(key, token);
    return token;
}

bool member_info(uintptr_t v, MemberDesc& out) {
    const bool field = v >= kFieldTokenBase && v < kMemberTokenLimit;
    const bool method = v >= kMethodTokenBase && v < kFieldTokenBase;
    if (!field && !method) {
        return false;
    }
    const uintptr_t base = field ? kFieldTokenBase : kMethodTokenBase;
    const uintptr_t index = (v - base) / 0x10ull;
    std::lock_guard<std::mutex> lock(token_mutex());
    auto& table = member_table();
    if (index == 0 || index > table.size()) {
        return false;
    }
    out = table[index - 1];
    return true;
}

// JNINativeInterface_ slot indices from the JNI 1.6 specification. Slots 0-3
// are reserved; the 229 function slots start at index 4.
enum NativeSlot : int {
    kGetVersion = 4,
    kFindClass = 6,
    kGetSuperclass = 10,
    kIsAssignableFrom = 11,
    kThrow = 13,
    kThrowNew = 14,
    kExceptionOccurred = 15,
    kExceptionDescribe = 16,
    kExceptionClear = 17,
    kNewGlobalRef = 21,
    kDeleteGlobalRef = 22,
    kDeleteLocalRef = 23,
    kIsSameObject = 24,
    kNewLocalRef = 25,
    kEnsureLocalCapacity = 26,
    kGetObjectClass = 31,
    kGetMethodID = 33,
    kCallObjectMethod = 34,
    kCallBooleanMethod = 37,
    kCallByteMethod = 40,
    kCallCharMethod = 43,
    kCallShortMethod = 46,
    kCallIntMethod = 49,
    kCallLongMethod = 52,
    kCallFloatMethod = 55,
    kCallDoubleMethod = 58,
    kCallVoidMethod = 61,
    kGetFieldID = 94,
    kGetObjectField = 95,
    kGetBooleanField = 96,
    kGetIntField = 100,
    kGetLongField = 101,
    kGetFloatField = 102,
    kGetDoubleField = 103,
    kGetStaticMethodID = 113,
    kCallStaticObjectMethod = 114,
    kCallStaticBooleanMethod = 117,
    kCallStaticByteMethod = 120,
    kCallStaticCharMethod = 123,
    kCallStaticShortMethod = 126,
    kCallStaticIntMethod = 129,
    kCallStaticLongMethod = 132,
    kCallStaticFloatMethod = 135,
    kCallStaticDoubleMethod = 138,
    kCallStaticVoidMethod = 141,
    kGetStaticFieldID = 144,
    kGetStaticObjectField = 145,
    kGetStaticBooleanField = 146,
    kGetStaticIntField = 150,
    kGetStaticLongField = 151,
    kGetStaticFloatField = 152,
    kGetStaticDoubleField = 153,
    kNewString = 163,
    kGetStringLength = 164,
    kNewStringUTF = 167,
    kGetStringUTFLength = 168,
    kGetStringUTFChars = 169,
    kReleaseStringUTFChars = 170,
    kRegisterNatives = 215,
    kGetJavaVM = 219,
    kGetStringRegion = 220,
    kGetStringUTFRegion = 221,
    // Phase 1.24b: UpdateSurfaceGame calls slot 0x710 (226) directly, which is
    // NewWeakGlobalRef in the JNI 1.6 table. It was falling through to
    // host_native_Unimplemented and returning NULL.
    kNewWeakGlobalRef = 226,
    kDeleteWeakGlobalRef = 227,
    kExceptionCheck = 228,
    kNewDirectByteBuffer = 229,
    kGetDirectBufferAddress = 230,
    kGetDirectBufferCapacity = 231,
    kGetObjectRefType = 232,
};

static_assert(sizeof(JNIInvokeInterface_) == 8 * sizeof(void *),
              "JNIInvokeInterface_ must be exactly 8 pointer-sized slots");
static_assert(offsetof(JNIInvokeInterface_, GetEnv) == 0x30,
              "JNIInvokeInterface_::GetEnv must be at byte offset 0x30");
static_assert(offsetof(JNIInvokeInterface_, AttachCurrentThreadAsDaemon) == 0x38,
              "JNIInvokeInterface_::AttachCurrentThreadAsDaemon must be at 0x38");
static_assert(sizeof(JNINativeInterface_) == 233 * sizeof(void *),
              "JNINativeInterface_ must be exactly 233 pointer-sized slots");
static_assert(offsetof(JNINativeInterface_, slots[228]) == 0x720,
              "JNINativeInterface_ slot 228 (ExceptionCheck) must be at 0x720");
static_assert(offsetof(JNIEnv_, functions) == 0,
              "JNIEnv_::functions must be the first member");

// ---------------------------------------------------------------------------
// JavaVM (JNIInvokeInterface_) stand-ins.
// ---------------------------------------------------------------------------

jint host_invoke_DestroyJavaVM(JavaVM*) {
    // UNVERIFIED: benign stand-in return value for the Phase 1 host stand-in.
    return JNI_OK;
}

jint host_invoke_AttachCurrentThread(JavaVM*, void** penv, void* args) {
    // Phase 1: bind the host JNIEnv wrapper into the attach context.
    // UNVERIFIED: benign stand-in behaviour.
    // JavaVMAttachArgs are accepted for contract fidelity but not interpreted.
    (void)args;
    if (penv != nullptr) {
        *penv = static_cast<void*>(host_env());
    }
    return JNI_OK;
}

jint host_invoke_DetachCurrentThread(JavaVM*) {
    // UNVERIFIED: benign stand-in return value for the Phase 1 host stand-in.
    return JNI_OK;
}

jint host_invoke_GetEnv(JavaVM*, void** penv, jint) {
    // Phase 1: bind the host JNIEnv wrapper into the caller context.
    // UNVERIFIED: benign stand-in behaviour; real ART would validate the version.
    if (penv != nullptr) {
        *penv = static_cast<void*>(host_env());
    }
    return JNI_OK;
}

jint host_invoke_AttachCurrentThreadAsDaemon(JavaVM*, void** penv, void* args) {
    // Phase 1: bind the host JNIEnv wrapper into the daemon context.
    // UNVERIFIED: benign stand-in behaviour.
    // JavaVMAttachArgs are accepted for contract fidelity but not interpreted.
    (void)args;
    if (penv != nullptr) {
        *penv = static_cast<void*>(host_env());
    }
    return JNI_OK;
}

// ---------------------------------------------------------------------------
// JNIEnv (JNINativeInterface_) stand-ins.
//
// Every slot is populated so a library that indexes the table can never reach
// a NULL function pointer. Slots without a meaningful host implementation point
// at host_native_Unimplemented, which returns 0 (null/false/JNI_OK).
// ---------------------------------------------------------------------------

jint host_native_Unimplemented() {
    return 0;
}

// Phase 1.10 Path B: record every (name, signature, fnPtr) triplet the library
// registers during JNI_OnLoad. Recording is side-effect-free; the driver only
// calls a recorded entry point when Path A has no exported symbol.
jint host_native_RegisterNatives(JNIEnv, jclass, const JNINativeMethodRecord* methods,
                                 jint n) {
    if (methods == nullptr || n <= 0) {
        return JNI_OK;
    }
    std::lock_guard<std::mutex> lock(token_mutex());
    auto& map = registered_natives();
    for (jint i = 0; i < n; ++i) {
        if (methods[i].name != nullptr) {
            map[methods[i].name] = methods[i].fnPtr;
        }
    }
    return JNI_OK;
}

jint host_native_GetVersion(JNIEnv, jint* result) {
    if (result != nullptr) {
        *result = JNI_VERSION_1_6;
    }
    return JNI_VERSION_1_6;
}

jclass host_native_FindClass(JNIEnv, const char* name) {
    // Phase 1.9 class provider: intern a non-null token per class name.
    return reinterpret_cast<jclass>(intern_class(name));
}

jclass host_native_GetObjectClass(JNIEnv, jobject obj) {
    const uintptr_t v = reinterpret_cast<uintptr_t>(obj);
    if (v == 0) {
        return nullptr;
    }
    if (is_class_token(v)) {
        return reinterpret_cast<jclass>(intern_class("java/lang/Class"));
    }
    return reinterpret_cast<jclass>(intern_class("java/lang/Object"));
}

jclass host_native_GetSuperclass(JNIEnv, jclass) {
    return reinterpret_cast<jclass>(intern_class("java/lang/Object"));
}

jboolean host_native_IsAssignableFrom(JNIEnv, jclass, jclass) {
    // Phase 1.9: permissive stand-in; the mock hierarchy is not modelled yet.
    return JNI_TRUE;
}

jthrowable host_native_ExceptionOccurred(JNIEnv) {
    return g_pending_exception;
}

void host_native_ExceptionDescribe(JNIEnv) {
    // Phase 1.11: the host has no Java throwable hierarchy to print; the
    //   pending state is deliberately left intact (as ART does).
}

void host_native_ExceptionClear(JNIEnv) {
    g_pending_exception = nullptr;
}

jint host_native_Throw(JNIEnv, jthrowable obj) {
    if (obj != nullptr) {
        g_pending_exception = obj;
    }
    return JNI_OK;
}

jint host_native_ThrowNew(JNIEnv, jclass, const char* message) {
    // Phase 1.11: no Java throwable hierarchy yet; use the shared opaque
    //   object token so ExceptionOccurred returns a non-null throwable and
    //   ExceptionCheck observes the pending state. The message is not
    //   retained (the mock throwable has no fields to model it yet).
    (void)message;
    g_pending_exception = reinterpret_cast<jthrowable>(kThrowableToken);
    return JNI_OK;
}

jobject host_native_NewGlobalRef(JNIEnv, jobject obj) {
    // Phase 1: the host stand-in has no global-reference table; pass through.
    return obj;
}

void host_native_DeleteGlobalRef(JNIEnv, jobject) {}

void host_native_DeleteLocalRef(JNIEnv, jobject) {}

jboolean host_native_IsSameObject(JNIEnv, jobject a, jobject b) {
    return (a == b) ? JNI_TRUE : JNI_FALSE;
}

jobject host_native_NewLocalRef(JNIEnv, jobject obj) {
    return obj;
}

// Phase 1.24b: weak global references. The host stand-in has no weak table, so
// hand out a distinct non-NULL token per call. Until now slots 226/227 fell
// through to host_native_Unimplemented (NULL), which is what UpdateSurfaceGame
// stored before returning.
static std::atomic<uintptr_t> g_weak_ref_counter{0x76000010};

jweak host_native_NewWeakGlobalRef(JNIEnv, jobject obj) {
    uintptr_t token = g_weak_ref_counter.fetch_add(1);
    fprintf(stderr, "[stub] jni: NewWeakGlobalRef obj=0x%lx -> token=0x%lx\n",
            (unsigned long)(uintptr_t)obj, (unsigned long)token);
    return reinterpret_cast<jweak>(token);
}

void host_native_DeleteWeakGlobalRef(JNIEnv, jweak ref) {
    fprintf(stderr, "[stub] jni: DeleteWeakGlobalRef ref=0x%lx (no-op)\n",
            (unsigned long)(uintptr_t)ref);
}

jint host_native_EnsureLocalCapacity(JNIEnv, jint) {
    return JNI_OK;
}

jmethodID host_native_GetMethodID(JNIEnv, jclass clazz, const char* name, const char* sig) {
    return reinterpret_cast<jmethodID>(
        intern_member(MemberKind::Method, reinterpret_cast<uintptr_t>(clazz), name, sig));
}

jmethodID host_native_GetStaticMethodID(JNIEnv, jclass clazz, const char* name, const char* sig) {
    return reinterpret_cast<jmethodID>(
        intern_member(MemberKind::StaticMethod, reinterpret_cast<uintptr_t>(clazz), name, sig));
}

jfieldID host_native_GetFieldID(JNIEnv, jclass clazz, const char* name, const char* sig) {
    return reinterpret_cast<jfieldID>(
        intern_member(MemberKind::Field, reinterpret_cast<uintptr_t>(clazz), name, sig));
}

jfieldID host_native_GetStaticFieldID(JNIEnv, jclass clazz, const char* name, const char* sig) {
    return reinterpret_cast<jfieldID>(
        intern_member(MemberKind::StaticField, reinterpret_cast<uintptr_t>(clazz), name, sig));
}

// Phase 1.9 invocation provider: return plausible fakes. Object-returning
// calls yield one shared non-null object token; scalar calls return zero and
// void calls do nothing. The token is deliberately not a host pointer, so a
// caller that stores it never gets a pointer into shim memory.
jobject host_native_CallObject(JNIEnv, jobject, jmethodID, ...) {
    return reinterpret_cast<jobject>(kObjectToken);
}

jboolean host_native_CallBoolean(JNIEnv, jobject, jmethodID, ...) {
    return JNI_FALSE;
}

jbyte host_native_CallByte(JNIEnv, jobject, jmethodID, ...) {
    return 0;
}

jchar host_native_CallChar(JNIEnv, jobject, jmethodID, ...) {
    return 0;
}

jshort host_native_CallShort(JNIEnv, jobject, jmethodID, ...) {
    return 0;
}

jint host_native_CallInt(JNIEnv, jobject, jmethodID, ...) {
    return 0;
}

jlong host_native_CallLong(JNIEnv, jobject, jmethodID, ...) {
    return 0;
}

jfloat host_native_CallFloat(JNIEnv, jobject, jmethodID, ...) {
    return 0.0f;
}

jdouble host_native_CallDouble(JNIEnv, jobject, jmethodID, ...) {
    return 0.0;
}

void host_native_CallVoid(JNIEnv, jobject, jmethodID, ...) {}

// Plausible values for the device-parameter fields libroblox reads through
// GetObjectField. Only the names observed at the device-info callsite are
// mapped; everything else falls back to a generic object token.
const char* plausible_string_field(const std::string& name) {
    if (name == "osVersion") return "11";
    if (name == "deviceName") return "roblox-android-executor";
    if (name == "appVersion") return "2.748.1527";
    if (name == "manufacturer") return "generic";
    if (name == "deviceSku") return "generic_x86_64";
    if (name == "appBuildVariant") return "release";
    if (name == "socModel") return "x86_64";
    return nullptr;
}

jobject host_native_GetObjectField(JNIEnv, jobject, jfieldID fid) {
    MemberDesc d;
    if (member_info(reinterpret_cast<uintptr_t>(fid), d)) {
        if (const char* v = plausible_string_field(d.name)) {
            return reinterpret_cast<jobject>(intern_string(v));
        }
    }
    return reinterpret_cast<jobject>(kObjectToken);
}

jboolean host_native_GetBooleanField(JNIEnv, jobject, jfieldID fid) {
    MemberDesc d;
    if (member_info(reinterpret_cast<uintptr_t>(fid), d) && d.name == "cpu64Bit") {
        return JNI_TRUE;
    }
    return JNI_FALSE;
}

jint host_native_GetIntField(JNIEnv, jobject, jfieldID) {
    return 0;
}

jlong host_native_GetLongField(JNIEnv, jobject, jfieldID) {
    return 0;
}

jfloat host_native_GetFloatField(JNIEnv, jobject, jfieldID) {
    return 0.0f;
}

jdouble host_native_GetDoubleField(JNIEnv, jobject, jfieldID) {
    return 0.0;
}

jstring host_native_NewStringUTF(JNIEnv, const char* s) {
    return reinterpret_cast<jstring>(intern_string(s));
}

jstring host_native_NewString(JNIEnv, const jchar*, jint) {
    return reinterpret_cast<jstring>(intern_string(""));
}

jint host_native_GetStringLength(JNIEnv, jstring s) {
    const std::string* p = string_from_token(reinterpret_cast<uintptr_t>(s));
    return (p != nullptr) ? static_cast<jint>(p->size()) : 0;
}

jint host_native_GetStringUTFLength(JNIEnv, jstring s) {
    return host_native_GetStringLength(nullptr, s);
}

const char* host_native_GetStringUTFChars(JNIEnv, jstring s, jboolean*) {
    const std::string* p = string_from_token(reinterpret_cast<uintptr_t>(s));
    return (p != nullptr) ? p->c_str() : "";
}

void host_native_ReleaseStringUTFChars(JNIEnv, jstring, const char*) {}

void host_native_GetStringRegion(JNIEnv, jstring, jint start, jint len, jchar* buf) {
    if (buf == nullptr) {
        return;
    }
    for (jint i = 0; i < len; ++i) {
        buf[i] = 0;
    }
    (void)start;
}

void host_native_GetStringUTFRegion(JNIEnv, jstring s, jint start, jint len, char* buf) {
    const std::string* p = string_from_token(reinterpret_cast<uintptr_t>(s));
    if (p == nullptr || buf == nullptr) {
        return;
    }
    for (jint i = 0; i < len; ++i) {
        const size_t at = static_cast<size_t>(start) + static_cast<size_t>(i);
        buf[i] = (at < p->size()) ? (*p)[at] : '\0';
    }
}

jint host_native_GetJavaVM(JNIEnv, JavaVM** pvm) {
    if (pvm != nullptr) {
        *pvm = &g_host_vm;
    }
    return JNI_OK;
}

jboolean host_native_ExceptionCheck(JNIEnv) {
    // Phase 1.11: report the per-thread pending throwable.
    return (g_pending_exception != nullptr) ? JNI_TRUE : JNI_FALSE;
}

jobject host_native_NewDirectByteBuffer(JNIEnv, void*, jlong) {
    return nullptr;
}

void* host_native_GetDirectBufferAddress(JNIEnv, jobject) {
    return nullptr;
}

jlong host_native_GetDirectBufferCapacity(JNIEnv, jobject) {
    return -1;
}

jint host_native_GetObjectRefType(JNIEnv, jobject) {
    return 0;  // JNIInvalidRefType
}

}  // namespace

jobject shim_shared_object() {
    // The same non-null opaque token every object-returning JNI call yields.
    // The driver passes it as the Java receiver; the shim never dereferences it.
    return reinterpret_cast<jobject>(kObjectToken);
}

void* shim_lookup_registered_native(const char* name) {
    if (name == nullptr) {
        return nullptr;
    }
    std::lock_guard<std::mutex> lock(token_mutex());
    const auto& map = registered_natives();
    const auto it = map.find(name);
    return (it != map.end()) ? it->second : nullptr;
}

JavaVM* JniState::g_vm = nullptr;
thread_local JNIEnv JniState::g_env = nullptr;

void JniState::set(JavaVM* vm, JNIEnv env) {
    // Phase 1.11: g_env is per-thread, matching ART's thread-local JNIEnv.
    g_vm = vm;
    g_env = env;
}

JNIEnv JniState::env() {
    return g_env;
}

JavaVM* JniState::vm() {
    return g_vm;
}

JavaVM* JniState::hostJavaVM() {
    // Phase 1 host stand-in: minimal JavaVM wrapping benign no-op interface
    //   tables. Used when no ART-backed VM is available on the Linux host.
    // UNVERIFIED: this is a Phase 1 stand-in, not a real ART runtime; the real
    //   libjnivm integration or ART substitute is a Phase 2/3 concern.
    //
    // Phase 1.8n: the tables use the real JNI ABI layout. GetEnv is reached at
    //   JNIInvokeInterface_ offset 0x30 and returns a C++ _JNIEnv wrapper whose
    //   functions table has all 233 slots populated (slot 228 is ExceptionCheck
    //   at offset 0x720).

    g_host_invoke.reserved0 = nullptr;
    g_host_invoke.reserved1 = nullptr;
    g_host_invoke.reserved2 = nullptr;
    g_host_invoke.DestroyJavaVM = &host_invoke_DestroyJavaVM;
    g_host_invoke.AttachCurrentThread = &host_invoke_AttachCurrentThread;
    g_host_invoke.DetachCurrentThread = &host_invoke_DetachCurrentThread;
    g_host_invoke.GetEnv = &host_invoke_GetEnv;
    g_host_invoke.AttachCurrentThreadAsDaemon = &host_invoke_AttachCurrentThreadAsDaemon;
    g_host_vm.functions = &g_host_invoke;

    for (auto& slot : g_host_native.slots) {
        slot = nullptr;
    }
    for (int i = 4; i < 233; ++i) {
        g_host_native.slots[i] =
            reinterpret_cast<JNIGenericFn>(&host_native_Unimplemented);
    }
    g_host_native.slots[kGetVersion] =
        reinterpret_cast<JNIGenericFn>(&host_native_GetVersion);
    g_host_native.slots[kFindClass] =
        reinterpret_cast<JNIGenericFn>(&host_native_FindClass);
    g_host_native.slots[kGetSuperclass] =
        reinterpret_cast<JNIGenericFn>(&host_native_GetSuperclass);
    g_host_native.slots[kIsAssignableFrom] =
        reinterpret_cast<JNIGenericFn>(&host_native_IsAssignableFrom);
    g_host_native.slots[kThrow] =
        reinterpret_cast<JNIGenericFn>(&host_native_Throw);
    g_host_native.slots[kThrowNew] =
        reinterpret_cast<JNIGenericFn>(&host_native_ThrowNew);
    g_host_native.slots[kExceptionOccurred] =
        reinterpret_cast<JNIGenericFn>(&host_native_ExceptionOccurred);
    g_host_native.slots[kExceptionDescribe] =
        reinterpret_cast<JNIGenericFn>(&host_native_ExceptionDescribe);
    g_host_native.slots[kExceptionClear] =
        reinterpret_cast<JNIGenericFn>(&host_native_ExceptionClear);
    g_host_native.slots[kNewGlobalRef] =
        reinterpret_cast<JNIGenericFn>(&host_native_NewGlobalRef);
    g_host_native.slots[kDeleteGlobalRef] =
        reinterpret_cast<JNIGenericFn>(&host_native_DeleteGlobalRef);
    g_host_native.slots[kDeleteLocalRef] =
        reinterpret_cast<JNIGenericFn>(&host_native_DeleteLocalRef);
    g_host_native.slots[kIsSameObject] =
        reinterpret_cast<JNIGenericFn>(&host_native_IsSameObject);
    g_host_native.slots[kNewLocalRef] =
        reinterpret_cast<JNIGenericFn>(&host_native_NewLocalRef);
    g_host_native.slots[kNewWeakGlobalRef] =
        reinterpret_cast<JNIGenericFn>(&host_native_NewWeakGlobalRef);
    g_host_native.slots[kDeleteWeakGlobalRef] =
        reinterpret_cast<JNIGenericFn>(&host_native_DeleteWeakGlobalRef);
    g_host_native.slots[kEnsureLocalCapacity] =
        reinterpret_cast<JNIGenericFn>(&host_native_EnsureLocalCapacity);
    g_host_native.slots[kGetObjectClass] =
        reinterpret_cast<JNIGenericFn>(&host_native_GetObjectClass);
    g_host_native.slots[kGetMethodID] =
        reinterpret_cast<JNIGenericFn>(&host_native_GetMethodID);
    g_host_native.slots[kGetFieldID] =
        reinterpret_cast<JNIGenericFn>(&host_native_GetFieldID);
    g_host_native.slots[kGetStaticMethodID] =
        reinterpret_cast<JNIGenericFn>(&host_native_GetStaticMethodID);
    g_host_native.slots[kGetStaticFieldID] =
        reinterpret_cast<JNIGenericFn>(&host_native_GetStaticFieldID);
    // Virtual Call* and static CallStatic* families. Each family has three
    // variants (plain, V, A) and the static family sits 80 slots after the
    // virtual one, in the same type order.
    {
        struct CallWire {
            int base;
            JNIGenericFn fn;
        };
        const CallWire wires[] = {
            {kCallObjectMethod, reinterpret_cast<JNIGenericFn>(&host_native_CallObject)},
            {kCallBooleanMethod, reinterpret_cast<JNIGenericFn>(&host_native_CallBoolean)},
            {kCallByteMethod, reinterpret_cast<JNIGenericFn>(&host_native_CallByte)},
            {kCallCharMethod, reinterpret_cast<JNIGenericFn>(&host_native_CallChar)},
            {kCallShortMethod, reinterpret_cast<JNIGenericFn>(&host_native_CallShort)},
            {kCallIntMethod, reinterpret_cast<JNIGenericFn>(&host_native_CallInt)},
            {kCallLongMethod, reinterpret_cast<JNIGenericFn>(&host_native_CallLong)},
            {kCallFloatMethod, reinterpret_cast<JNIGenericFn>(&host_native_CallFloat)},
            {kCallDoubleMethod, reinterpret_cast<JNIGenericFn>(&host_native_CallDouble)},
            {kCallVoidMethod, reinterpret_cast<JNIGenericFn>(&host_native_CallVoid)},
        };
        for (const auto& w : wires) {
            for (int i = 0; i < 3; ++i) {
                g_host_native.slots[w.base + i] = w.fn;
                g_host_native.slots[w.base + 80 + i] = w.fn;
            }
        }
    }
    g_host_native.slots[kGetObjectField] =
        reinterpret_cast<JNIGenericFn>(&host_native_GetObjectField);
    g_host_native.slots[kGetBooleanField] =
        reinterpret_cast<JNIGenericFn>(&host_native_GetBooleanField);
    g_host_native.slots[kGetIntField] =
        reinterpret_cast<JNIGenericFn>(&host_native_GetIntField);
    g_host_native.slots[kGetLongField] =
        reinterpret_cast<JNIGenericFn>(&host_native_GetLongField);
    g_host_native.slots[kGetFloatField] =
        reinterpret_cast<JNIGenericFn>(&host_native_GetFloatField);
    g_host_native.slots[kGetDoubleField] =
        reinterpret_cast<JNIGenericFn>(&host_native_GetDoubleField);
    g_host_native.slots[kGetStaticObjectField] =
        reinterpret_cast<JNIGenericFn>(&host_native_GetObjectField);
    g_host_native.slots[kGetStaticBooleanField] =
        reinterpret_cast<JNIGenericFn>(&host_native_GetBooleanField);
    g_host_native.slots[kGetStaticIntField] =
        reinterpret_cast<JNIGenericFn>(&host_native_GetIntField);
    g_host_native.slots[kGetStaticLongField] =
        reinterpret_cast<JNIGenericFn>(&host_native_GetLongField);
    g_host_native.slots[kGetStaticFloatField] =
        reinterpret_cast<JNIGenericFn>(&host_native_GetFloatField);
    g_host_native.slots[kGetStaticDoubleField] =
        reinterpret_cast<JNIGenericFn>(&host_native_GetDoubleField);
    g_host_native.slots[kNewString] =
        reinterpret_cast<JNIGenericFn>(&host_native_NewString);
    g_host_native.slots[kGetStringLength] =
        reinterpret_cast<JNIGenericFn>(&host_native_GetStringLength);
    g_host_native.slots[kNewStringUTF] =
        reinterpret_cast<JNIGenericFn>(&host_native_NewStringUTF);
    g_host_native.slots[kGetStringUTFLength] =
        reinterpret_cast<JNIGenericFn>(&host_native_GetStringUTFLength);
    g_host_native.slots[kGetStringUTFChars] =
        reinterpret_cast<JNIGenericFn>(&host_native_GetStringUTFChars);
    g_host_native.slots[kReleaseStringUTFChars] =
        reinterpret_cast<JNIGenericFn>(&host_native_ReleaseStringUTFChars);
    g_host_native.slots[kGetStringRegion] =
        reinterpret_cast<JNIGenericFn>(&host_native_GetStringRegion);
    g_host_native.slots[kGetStringUTFRegion] =
        reinterpret_cast<JNIGenericFn>(&host_native_GetStringUTFRegion);
    g_host_native.slots[kRegisterNatives] =
        reinterpret_cast<JNIGenericFn>(&host_native_RegisterNatives);
    g_host_native.slots[kGetJavaVM] =
        reinterpret_cast<JNIGenericFn>(&host_native_GetJavaVM);
    g_host_native.slots[kExceptionCheck] =
        reinterpret_cast<JNIGenericFn>(&host_native_ExceptionCheck);
    g_host_native.slots[kNewDirectByteBuffer] =
        reinterpret_cast<JNIGenericFn>(&host_native_NewDirectByteBuffer);
    g_host_native.slots[kGetDirectBufferAddress] =
        reinterpret_cast<JNIGenericFn>(&host_native_GetDirectBufferAddress);
    g_host_native.slots[kGetDirectBufferCapacity] =
        reinterpret_cast<JNIGenericFn>(&host_native_GetDirectBufferCapacity);
    g_host_native.slots[kGetObjectRefType] =
        reinterpret_cast<JNIGenericFn>(&host_native_GetObjectRefType);

    g_vm = &g_host_vm;
    g_env = host_env();
    return g_vm;
}

}  // namespace ls
