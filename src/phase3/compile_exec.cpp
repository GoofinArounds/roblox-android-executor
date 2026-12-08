// Phase 3C — Luau compilation and execution tests.
//
// Independent tests that exercise Luau source compilation, bytecode handling,
// loading, and execution using the public Luau C API
// (https://luau.org/api/). No interaction with libroblox.so or Roblox's
// private runtime.
//
// Build-hash / source identity:
//   Luau source:   src/third_party/luau (git 5d0e79e "Sync to upstream/release/749")
//   Compiler:      host gcc (see scripts/build.sh / CMake configuration)
//   Build type:    Release
//   Luau config:   LUA_EXTERN_C=ON (longjmp error handling, extern "C" API)
//
// Compilation flow: luau_compile(source -> bytecode) -> luau_load(bytecode)
//                   -> lua_pcall(execute)

#include "lua.h"
#include "lualib.h"
#include "luacode.h"

#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

// ---------------------------------------------------------------------------
// Simple allocator for test VMs.
// ---------------------------------------------------------------------------

static void* test_allocator(void* ud, void* ptr, size_t osize, size_t nsize) {
    (void)ud;
    if (nsize == 0) {
        if (ptr != nullptr) std::free(ptr);
        return nullptr;
    }
    return std::realloc(ptr, nsize);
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

// Compile Luau source to bytecode using luau_compile. Returns allocated
// bytecode (caller must free) and sets *outsize. Returns nullptr on failure.
static char* compile_source(const char* source, size_t* outsize) {
    lua_CompileOptions opts = {};
    opts.optimizationLevel = 1;
    opts.debugLevel = 0;
    opts.typeInfoLevel = 0;
    opts.coverageLevel = 0;
    opts.vectorPrecision = 0;
    opts.mutableGlobals = nullptr;
    opts.userdataTypes = nullptr;
    opts.librariesWithKnownMembers = nullptr;
    opts.libraryMemberTypeCb = nullptr;
    opts.libraryMemberConstantCb = nullptr;
    opts.disabledBuiltins = nullptr;
    return luau_compile(source, strlen(source), &opts, outsize);
}

static int c_print(lua_State* L) {
    int n = lua_gettop(L);
    for (int i = 1; i <= n; ++i) {
        if (lua_isstring(L, i)) {
            fprintf(stderr, "%s", lua_tostring(L, i));
        } else {
            fprintf(stderr, "<non-string>");
        }
        if (i < n) fprintf(stderr, "\t");
    }
    fprintf(stderr, "\n");
    return 0;
}

// ---------------------------------------------------------------------------
// Test 1: Source compilation and execution (luau_compile + luau_load + lua_pcall)
// ---------------------------------------------------------------------------

static void test_compile_and_execute() {
    TEST_BEGIN("Source compilation and execution");

    lua_State* L = lua_newstate(test_allocator, nullptr);
    TEST_CHECK(L != nullptr);
    if (L == nullptr) {
        TEST_END("Source compilation and execution");
        return;
    }

    // Register a print function so Luau code can output.
    lua_pushcfunction(L, c_print, "c_print");
    lua_setglobal(L, "print");

    // Simple Luau source.
    const char* src = R"(
        print("hello from luau")
        local x = 40
        local y = 2
        return x + y
    )";

    // Compile source to bytecode.
    size_t bytecode_size = 0;
    char* bytecode = compile_source(src, &bytecode_size);
    TEST_CHECK(bytecode != nullptr);
    TEST_CHECK(bytecode_size > 0);
    if (bytecode == nullptr) {
        lua_close(L);
        TEST_END("Source compilation and execution");
        return;
    }

    // Load the bytecode.
    int rc = luau_load(L, "test_chunk", bytecode, bytecode_size, 0);
    fprintf(stderr, "[test]   luau_load rc=%d\n", rc);
    TEST_CHECK(rc == LUA_OK);

    // Execute the loaded chunk.
    rc = lua_pcall(L, 0, 1, 0);
    fprintf(stderr, "[test]   lua_pcall rc=%d\n", rc);
    TEST_CHECK(rc == LUA_OK);

    // The chunk returned one value (x + y = 42).
    TEST_CHECK(lua_isnumber(L, -1));
    double result = lua_tonumber(L, -1);
    TEST_CHECK_EQ(static_cast<int>(result), 42);
    lua_pop(L, 1);

    std::free(bytecode);
    lua_close(L);
    TEST_END("Source compilation and execution");
}

// ---------------------------------------------------------------------------
// Test 2: Bytecode loading (pre-compiled bytecode)
// ---------------------------------------------------------------------------

static void test_bytecode_loading() {
    TEST_BEGIN("Bytecode loading");

    lua_State* L = lua_newstate(test_allocator, nullptr);
    TEST_CHECK(L != nullptr);
    if (L == nullptr) {
        TEST_END("Bytecode loading");
        return;
    }

    // Compile a simple expression to bytecode.
    const char* src = "return 7 * 6";
    size_t bytecode_size = 0;
    char* bytecode = compile_source(src, &bytecode_size);
    TEST_CHECK(bytecode != nullptr);
    if (bytecode == nullptr) {
        lua_close(L);
        TEST_END("Bytecode loading");
        return;
    }

    int rc = luau_load(L, "bytecode_test", bytecode, bytecode_size, 0);
    TEST_CHECK(rc == LUA_OK);

    rc = lua_pcall(L, 0, 1, 0);
    TEST_CHECK(rc == LUA_OK);
    TEST_CHECK(lua_isnumber(L, -1));
    double result = lua_tonumber(L, -1);
    TEST_CHECK_EQ(static_cast<int>(result), 42);
    lua_pop(L, 1);

    std::free(bytecode);
    lua_close(L);
    TEST_END("Bytecode loading");
}

// ---------------------------------------------------------------------------
// Test 3: Invalid input handling (syntax errors during compilation)
// ---------------------------------------------------------------------------

static void test_invalid_input() {
    TEST_BEGIN("Invalid input handling");

    lua_State* L = lua_newstate(test_allocator, nullptr);
    TEST_CHECK(L != nullptr);
    if (L == nullptr) {
        TEST_END("Invalid input handling");
        return;
    }

    // Malformed Luau source should produce error bytecode.
    const char* bad_src = "local x = "; // incomplete statement
    size_t bytecode_size = 0;
    char* bytecode = compile_source(bad_src, &bytecode_size);
    // luau_compile returns bytecode with encoded error on failure; check size
    // is non-null but the load will fail.
    TEST_CHECK(bytecode != nullptr);

    int rc = luau_load(L, "bad_chunk", bytecode, bytecode_size, 0);
    fprintf(stderr, "[test]   bad src luau_load rc=%d\n", rc);
    TEST_CHECK(rc != LUA_OK); // syntax/compile error

    if (bytecode) std::free(bytecode);

    // Empty source compiles to valid bytecode (returns nil).
    bytecode = compile_source("", &bytecode_size);
    TEST_CHECK(bytecode != nullptr);
    rc = luau_load(L, "empty", bytecode, bytecode_size, 0);
    TEST_CHECK(rc == LUA_OK);
    rc = lua_pcall(L, 0, 0, 0);
    TEST_CHECK(rc == LUA_OK);
    if (bytecode) std::free(bytecode);

    lua_close(L);
    TEST_END("Invalid input handling");
}

// ---------------------------------------------------------------------------
// Test 4: Runtime error handling (pcall catches runtime errors)
// ---------------------------------------------------------------------------

static void test_runtime_errors() {
    TEST_BEGIN("Runtime error handling");

    lua_State* L = lua_newstate(test_allocator, nullptr);
    TEST_CHECK(L != nullptr);
    if (L == nullptr) {
        TEST_END("Runtime error handling");
        return;
    }

    // Luau code that causes a runtime error (calling nil as a function).
    const char* error_src = "local f = nil; f()";
    size_t bytecode_size = 0;
    char* bytecode = compile_source(error_src, &bytecode_size);
    TEST_CHECK(bytecode != nullptr);

    int rc = luau_load(L, "runtime_error", bytecode, bytecode_size, 0);
    TEST_CHECK(rc == LUA_OK); // compiles fine

    // Execution should fail at runtime.
    rc = lua_pcall(L, 0, 0, 0);
    TEST_CHECK(rc != LUA_OK); // runtime error

    // Error object should be on the stack.
    TEST_CHECK(lua_isstring(L, -1) || lua_type(L, -1) == LUA_TTABLE);
    lua_pop(L, 1);

    // After the error, stack is clean.
    TEST_CHECK_EQ(lua_gettop(L), 0);

    if (bytecode) std::free(bytecode);
    lua_close(L);
    TEST_END("Runtime error handling");
}

// ---------------------------------------------------------------------------
// Test 5: Multiple chunks in one VM
// ---------------------------------------------------------------------------

static void test_multiple_chunks() {
    TEST_BEGIN("Multiple chunks in one VM");

    lua_State* L = lua_newstate(test_allocator, nullptr);
    TEST_CHECK(L != nullptr);
    if (L == nullptr) {
        TEST_END("Multiple chunks in one VM");
        return;
    }

    // Chunk 1: define a global.
    const char* src1 = "answer = 42";
    size_t bytecode_size = 0;
    char* bytecode = compile_source(src1, &bytecode_size);
    TEST_CHECK(bytecode != nullptr);

    int rc = luau_load(L, "chunk1", bytecode, bytecode_size, 0);
    TEST_CHECK(rc == LUA_OK);
    if (bytecode) std::free(bytecode);
    rc = lua_pcall(L, 0, 0, 0);
    TEST_CHECK(rc == LUA_OK);

    // Chunk 2: use the global.
    const char* src2 = "return answer * 2";
    bytecode = compile_source(src2, &bytecode_size);
    TEST_CHECK(bytecode != nullptr);

    rc = luau_load(L, "chunk2", bytecode, bytecode_size, 0);
    TEST_CHECK(rc == LUA_OK);
    if (bytecode) std::free(bytecode);
    rc = lua_pcall(L, 0, 1, 0);
    TEST_CHECK(rc == LUA_OK);
    TEST_CHECK(lua_isnumber(L, -1));
    double result = lua_tonumber(L, -1);
    TEST_CHECK_EQ(static_cast<int>(result), 84);
    lua_pop(L, 1);

    lua_close(L);
    TEST_END("Multiple chunks in one VM");
}

// ---------------------------------------------------------------------------
// Test 6: luau_loadlazy (lazy compilation)
// ---------------------------------------------------------------------------

static void test_lazy_compilation() {
    TEST_BEGIN("Lazy compilation (luau_loadlazy)");

    lua_State* L = lua_newstate(test_allocator, nullptr);
    TEST_CHECK(L != nullptr);
    if (L == nullptr) {
        TEST_END("Lazy compilation (luau_loadlazy)");
        return;
    }

    const char* src = "return 123";
    size_t bytecode_size = 0;
    char* bytecode = compile_source(src, &bytecode_size);
    TEST_CHECK(bytecode != nullptr);

    // luau_loadlazy defers function construction until first access.
    int rc = luau_loadlazy(L, "lazy", bytecode, bytecode_size, 0, nullptr, nullptr);
    fprintf(stderr, "[test]   luau_loadlazy rc=%d\n", rc);
    TEST_CHECK(rc == LUA_OK);
    if (bytecode) std::free(bytecode);

    rc = lua_pcall(L, 0, 1, 0);
    TEST_CHECK(rc == LUA_OK);
    TEST_CHECK(lua_isnumber(L, -1));
    double result = lua_tonumber(L, -1);
    TEST_CHECK_EQ(static_cast<int>(result), 123);
    lua_pop(L, 1);

    lua_close(L);
    TEST_END("Lazy compilation (luau_loadlazy)");
}

// ---------------------------------------------------------------------------
// Test 7: Environment parameter (env index)
// ---------------------------------------------------------------------------

static void test_environment() {
    TEST_BEGIN("Environment parameter");

    lua_State* L = lua_newstate(test_allocator, nullptr);
    TEST_CHECK(L != nullptr);
    if (L == nullptr) {
        TEST_END("Environment parameter");
        return;
    }

    // Create a new table to use as the environment.
    lua_createtable(L, 0, 0);
    lua_pushnumber(L, 7);
    lua_setfield(L, -2, "secret");
    // Stack: [env_table]

    // Compile a chunk that reads from the environment.
    const char* src = "return secret * 3";
    size_t bytecode_size = 0;
    char* bytecode = compile_source(src, &bytecode_size);
    TEST_CHECK(bytecode != nullptr);

    // Load a chunk that reads from the environment (env index = 1).
    int rc = luau_load(L, "env_test", bytecode, bytecode_size, 1);
    TEST_CHECK(rc == LUA_OK);
    if (bytecode) std::free(bytecode);

    rc = lua_pcall(L, 0, 1, 0);
    TEST_CHECK(rc == LUA_OK);
    TEST_CHECK(lua_isnumber(L, -1));
    double result = lua_tonumber(L, -1);
    TEST_CHECK_EQ(static_cast<int>(result), 21);
    lua_pop(L, 1);

    lua_close(L);
    TEST_END("Environment parameter");
}

// ---------------------------------------------------------------------------
// main
// ---------------------------------------------------------------------------

int main() {
    fprintf(stderr, "=== Phase 3C: Luau Compilation and Execution Tests ===\n");

    test_compile_and_execute();
    test_bytecode_loading();
    test_invalid_input();
    test_runtime_errors();
    test_multiple_chunks();
    test_lazy_compilation();
    test_environment();

    if (g_test_failures == 0) {
        fprintf(stderr, "PASS: Phase 3C compilation and execution tests\n");
        printf("PASS: Phase 3C compilation and execution tests\n");
        return 0;
    } else {
        fprintf(stderr, "FAIL: %d test check(s) failed\n", g_test_failures);
        printf("FAIL: %d test check(s) failed\n", g_test_failures);
        return 1;
    }
}
