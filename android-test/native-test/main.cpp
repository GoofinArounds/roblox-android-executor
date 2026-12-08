// Phase 3.6E — Luau on Android native test
//
// Standalone native executable that tests Luau VM creation and execution
// on a real Android environment. No JNI needed — tests the Luau C API directly.
//
// Build: cmake -B build -DCMAKE_TOOLCHAIN_FILE=$ANDROID_NDK/build/cmake/android.toolchain.cmake -DANDROID_ABI=x86_64 -DANDROID_PLATFORM=android-34
//        cmake --build build
// Run:   adb push build/native_test_runtime /data/local/tmp/
//        adb shell /data/local/tmp/native_test_runtime

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <unistd.h>

extern "C" {
#include "lua.h"
#include "lualib.h"
#include "luacode.h"
}

// Simple allocator
static void* test_alloc(void* ud, void* ptr, size_t osize, size_t nsize) {
    (void)ud;
    if (nsize == 0) {
        free(ptr);
        return nullptr;
    }
    return realloc(ptr, nsize);
}

static int g_pass = 0;
static int g_fail = 0;

#define CHECK(cond)                                             \
    do {                                                        \
        if (!(cond)) {                                          \
            fprintf(stderr, "FAIL: %s line %d\n", #cond, __LINE__); \
            g_fail++;                                           \
        } else {                                                \
            g_pass++;                                           \
        }                                                       \
    } while (0)

static int c_print(lua_State* L) {
    int n = lua_gettop(L);
    for (int i = 1; i <= n; ++i) {
        if (lua_isstring(L, i)) {
            fprintf(stderr, "%s", lua_tostring(L, i));
        }
        if (i < n) fprintf(stderr, "\t");
    }
    fprintf(stderr, "\n");
    return 0;
}

int main() {
    fprintf(stderr, "=== Phase 3.6E: Luau on Android Native Test ===\n");

    // Test 1: VM creation
    lua_State* L = lua_newstate(test_alloc, nullptr);
    CHECK(L != nullptr);
    if (L == nullptr) {
        fprintf(stderr, "ABORT: cannot create VM\n");
        return 1;
    }
    fprintf(stderr, "PASS: VM created\n");

    // Test 2: Main thread identity
    lua_State* main_thread = lua_mainthread(L);
    CHECK(main_thread == L);
    fprintf(stderr, "PASS: Main thread identity\n");

    // Test 3: Stack operations
    lua_pushstring(L, "hello");
    CHECK(lua_isstring(L, -1));
    lua_pushnumber(L, 42.0);
    CHECK(lua_isnumber(L, -1));
    lua_settop(L, 0);
    CHECK(lua_gettop(L) == 0);
    fprintf(stderr, "PASS: Stack operations\n");

    // Test 4: Global registration and retrieval
    lua_pushcfunction(L, c_print, "c_print");
    lua_setglobal(L, "print");
    lua_getglobal(L, "print");
    CHECK(lua_isfunction(L, -1));
    lua_pop(L, 1);
    fprintf(stderr, "PASS: Global registration\n");

    // Test 5: Compile and execute Luau source
    const char* src = R"(
        print("hello from Luau on Android")
        local x = 40
        local y = 2
        return x + y
    )";

    size_t bytecode_size = 0;
    char* bytecode = luau_compile(src, strlen(src), nullptr, &bytecode_size);
    CHECK(bytecode != nullptr);
    if (bytecode == nullptr) {
        fprintf(stderr, "FAIL: luau_compile returned null\n");
        lua_close(L);
        return 1;
    }
    fprintf(stderr, "PASS: Luau source compilation (%zu bytes)\n", bytecode_size);

    int rc = luau_load(L, "test", bytecode, bytecode_size, 0);
    CHECK(rc == 0);
    free(bytecode);

    rc = lua_pcall(L, 0, 1, 0);
    CHECK(rc == 0);
    CHECK(lua_isnumber(L, -1));
    double result = lua_tonumber(L, -1);
    CHECK((int)result == 42);
    lua_pop(L, 1);
    fprintf(stderr, "PASS: Luau compile + load + execute (result=42)\n");

    // Test 6: Error handling
    const char* error_src = "return undefined_variable + 1";
    size_t ec_size = 0;
    char* ebytecode = luau_compile(error_src, strlen(error_src), nullptr, &ec_size);
    CHECK(ebytecode != nullptr);
    rc = luau_load(L, "err", ebytecode, ec_size, 0);
    CHECK(rc == 0);
    free(ebytecode);

    rc = lua_pcall(L, 0, 0, 0);
    CHECK(rc != 0); // Should fail at runtime
    lua_pop(L, 1);
    fprintf(stderr, "PASS: Runtime error handling\n");

    // Test 7: Memory cleanup
    lua_gc(L, LUA_GCCOLLECT, 0);
    lua_close(L);
    fprintf(stderr, "PASS: VM destruction and GC\n");

    // Summary
    fprintf(stderr, "\n=== Results: %d passed, %d failed ===\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
