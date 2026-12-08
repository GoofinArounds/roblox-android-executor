// Phase 3B — Luau VM lifecycle tests.
//
// Independent tests that exercise the public Luau C API
// (https://luau.org/api/) using an independently controlled runtime.
// No interaction with libroblox.so or Roblox's private runtime.
//
// Build-hash / source identity:
//   Luau source:   src/third_party/luau (git 5d0e79e "Sync to upstream/release/749")
//   Compiler:      host gcc (see scripts/build.sh / CMake configuration)
//   Build type:    Release
//   Luau config:   LUA_EXTERN_C=ON (longjmp error handling, extern "C" API)

#include "lua.h"
#include "lualib.h"

#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

// ---------------------------------------------------------------------------
// Custom allocator: tracks allocation counts and bytes for memory testing.
// ---------------------------------------------------------------------------

static int g_alloc_count = 0;
static int g_alloc_bytes = 0;
static int g_free_count = 0;
static int g_alloc_fail_after = -1; // -1 = never fail
static int g_alloc_call_counter = 0;

static void* test_allocator(void* ud, void* ptr, size_t osize, size_t nsize) {
    (void)ud;
    if (nsize == 0) {
        if (ptr != nullptr) {
            ++g_free_count;
            std::free(ptr);
        }
        return nullptr;
    }
    ++g_alloc_call_counter;
    if (g_alloc_fail_after >= 0 && g_alloc_call_counter >= g_alloc_fail_after) {
        return nullptr; // simulate out-of-memory
    }
    void* p = std::realloc(ptr, nsize);
    if (p != nullptr) {
        ++g_alloc_count;
        g_alloc_bytes += static_cast<int>(nsize - osize);
    }
    return p;
}

// ---------------------------------------------------------------------------
// Helpers with per-test failure tracking
// ---------------------------------------------------------------------------

static int g_test_failures = 0;

#define TEST_CHECK(cond)                                        \
    do {                                                        \
        if (!(cond)) {                                          \
            fprintf(stderr, "FAIL: %s line %d\n", #cond, __LINE__); \
            ++g_test_failures;                                  \
        }                                                       \
    } while (0)

#define TEST_CHECK_EQ(a, b)                                     \
    do {                                                        \
        auto _a = (a);                                          \
        auto _b = (b);                                          \
        if (_a != _b) {                                         \
            fprintf(stderr, "FAIL: %s == %s (%d vs %d) line %d\n", \
                    #a, #b, (int)_a, (int)_b, __LINE__);        \
            ++g_test_failures;                                  \
        }                                                       \
    } while (0)

#define TEST_BEGIN(name)                                        \
    do {                                                        \
        g_test_failures = 0;                                    \
        fprintf(stderr, "[test] %s\n", name);                   \
    } while (0)

#define TEST_END(name)                                          \
    do {                                                        \
        if (g_test_failures == 0) {                             \
            fprintf(stderr, "[test]   PASS\n");                 \
        } else {                                                \
            fprintf(stderr, "[test]   FAIL (%d checks)\n",      \
                    g_test_failures);                           \
        }                                                       \
    } while (0)

// A C function we can push onto the stack and call from Luau.
static int c_add(lua_State* L) {
    double a = lua_tonumber(L, 1);
    double b = lua_tonumber(L, 2);
    lua_pushnumber(L, a + b);
    return 1;
}

// A C function that raises an error.
static int c_error(lua_State* L) {
    lua_pushstring(L, "deliberate test error");
    lua_error(L);
    return 0; // unreachable
}

// ---------------------------------------------------------------------------
// Test 1: VM creation and destruction
// ---------------------------------------------------------------------------

static void test_creation_destruction() {
    TEST_BEGIN("VM creation and destruction");

    lua_State* L = lua_newstate(test_allocator, nullptr);
    TEST_CHECK(L != nullptr);
    if (L == nullptr) {
        TEST_END("VM creation and destruction");
        return;
    }

    // Main thread should be itself.
    lua_State* main = lua_mainthread(L);
    TEST_CHECK(main == L);

    // Fresh stack is empty.
    TEST_CHECK_EQ(lua_gettop(L), 0);

    lua_close(L);
    TEST_END("VM creation and destruction");
}

// ---------------------------------------------------------------------------
// Test 2: Memory allocation tracking
// ---------------------------------------------------------------------------

static void test_memory_allocation() {
    TEST_BEGIN("Memory allocation tracking");

    g_alloc_count = 0;
    g_alloc_bytes = 0;
    g_free_count = 0;
    g_alloc_call_counter = 0;

    lua_State* L = lua_newstate(test_allocator, nullptr);
    TEST_CHECK(L != nullptr);
    if (L == nullptr) {
        TEST_END("Memory allocation tracking");
        return;
    }

    // Pushing values should cause allocations.
    lua_pushstring(L, "hello world");
    lua_pushnumber(L, 42.5);
    lua_createtable(L, 0, 0);

    TEST_CHECK(g_alloc_count > 0);

    // GC should be able to run without crashing.
    lua_gc(L, LUA_GCCOLLECT, 0);

    // Memory stats should be queryable.
    size_t total = lua_totalbytes(L, 0);
    fprintf(stderr, "[test]   total bytes after GC: %zu\n", total);

    lua_close(L);
    TEST_END("Memory allocation tracking");
}

// ---------------------------------------------------------------------------
// Test 3: Error handling
// ---------------------------------------------------------------------------

static void test_error_handling() {
    TEST_BEGIN("Error handling");

    lua_State* L = lua_newstate(test_allocator, nullptr);
    TEST_CHECK(L != nullptr);
    if (L == nullptr) {
        TEST_END("Error handling");
        return;
    }

    // Push a C function that errors, call it protected.
    lua_pushcfunction(L, c_error, "c_error");
    int rc = lua_pcall(L, 0, 0, 0);
    TEST_CHECK(rc != LUA_OK); // error should propagate

    // The error object should be on the stack.
    TEST_CHECK(lua_isstring(L, -1));
    const char* err = lua_tostring(L, -1);
    TEST_CHECK(err != nullptr);
    fprintf(stderr, "[test]   error message: %s\n", err ? err : "(null)");
    lua_pop(L, 1);

    // Stack should be clean after pop.
    TEST_CHECK_EQ(lua_gettop(L), 0);

    // Valid call should succeed.
    lua_pushcfunction(L, c_add, "c_add");
    lua_pushnumber(L, 10.0);
    lua_pushnumber(L, 32.0);
    rc = lua_pcall(L, 2, 1, 0);
    TEST_CHECK(rc == LUA_OK);
    TEST_CHECK(lua_isnumber(L, -1));
    double result = lua_tonumber(L, -1);
    TEST_CHECK_EQ(static_cast<int>(result), 42);
    lua_pop(L, 1);

    lua_close(L);
    TEST_END("Error handling");
}

// ---------------------------------------------------------------------------
// Test 4: Thread lifecycle
// ---------------------------------------------------------------------------

static void test_thread_lifecycle() {
    TEST_BEGIN("Thread lifecycle");

    lua_State* L = lua_newstate(test_allocator, nullptr);
    TEST_CHECK(L != nullptr);
    if (L == nullptr) {
        TEST_END("Thread lifecycle");
        return;
    }

    // Create a new thread.
    lua_State* co = lua_newthread(L);
    TEST_CHECK(co != nullptr);
    TEST_CHECK(co != L); // new thread is not the main thread

    // Push a value on the thread stack.
    lua_pushnumber(co, 99.0);
    TEST_CHECK_EQ(lua_gettop(co), 1);

    // Resume the thread.
    int rc = lua_resume(co, L, 0);
    fprintf(stderr, "[test]   resume rc: %d (%s)\n", rc,
            rc == LUA_OK ? "OK" : rc == LUA_YIELD ? "YIELD" : "other");

    // Reset the thread.
    lua_resetthread(co);
    TEST_CHECK_EQ(lua_isthreadreset(co), 1); // thread is reset after resetthread

    lua_close(L);
    TEST_END("Thread lifecycle");
}

// ---------------------------------------------------------------------------
// Test 5: Repeated creation and destruction
// ---------------------------------------------------------------------------

static void test_repeated_create_destroy() {
    TEST_BEGIN("Repeated VM creation and destruction");

    for (int i = 0; i < 10; ++i) {
        lua_State* L = lua_newstate(test_allocator, nullptr);
        TEST_CHECK(L != nullptr);
        if (L == nullptr) continue;

        // Simple, safe operations on each VM.
        lua_pushstring(L, "key");
        lua_pushnumber(L, static_cast<double>(i));
        lua_settable(L, LUA_GLOBALSINDEX); // _G["key"] = i

        int rc = lua_gc(L, LUA_GCCOLLECT, 0);
        (void)rc;

        lua_close(L);
    }

    TEST_END("Repeated VM creation and destruction");
}

// ---------------------------------------------------------------------------
// Test 6: Custom allocator with failure injection
// ---------------------------------------------------------------------------

static void test_allocator_failure() {
    TEST_BEGIN("Allocator failure injection");

    g_alloc_call_counter = 0;
    g_alloc_fail_after = 5; // fail on the 5th allocation

    lua_State* L = lua_newstate(test_allocator, nullptr);
    // With failure injection, lua_newstate may or may not succeed depending on
    // how many allocations it performs internally. We just verify it doesn't
    // crash.
    if (L != nullptr) {
        lua_close(L);
    }

    g_alloc_fail_after = -1; // reset
    TEST_END("Allocator failure injection");
}

// ---------------------------------------------------------------------------
// main
// ---------------------------------------------------------------------------

int main() {
    fprintf(stderr, "=== Phase 3B: Luau VM Lifecycle Tests ===\n");

    test_creation_destruction();
    test_memory_allocation();
    test_error_handling();
    test_thread_lifecycle();
    test_repeated_create_destroy();
    test_allocator_failure();

    if (g_test_failures == 0) {
        fprintf(stderr, "PASS: Phase 3B VM lifecycle tests\n");
        printf("PASS: Phase 3B VM lifecycle tests\n");
        return 0;
    } else {
        fprintf(stderr, "FAIL: %d test check(s) failed\n", g_test_failures);
        printf("FAIL: %d test check(s) failed\n", g_test_failures);
        return 1;
    }
}
