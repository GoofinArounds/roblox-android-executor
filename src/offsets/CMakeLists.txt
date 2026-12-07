# Phase 2a: static offset dumper.
#
# Pure file analysis; the only external dependency is libcurl for the optional
# rbxoffsets.com cross-reference. If libcurl is absent the client compiles to a
# "disabled" status instead of failing the build.

add_library(rbx_offsets_core STATIC
    markers.cpp
    sigscan.cpp
    signatures.cpp
    version_pin.cpp
    rbxoffsets_client.cpp
)

target_include_directories(rbx_offsets_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

find_package(CURL QUIET)
if(CURL_FOUND)
    # System has libcurl.so.4 but no libcurl.so symlink (read-only /usr).
    # Link directly to the versioned runtime library.
    target_link_libraries(rbx_offsets_core PUBLIC /usr/lib64/libcurl.so.4)
    target_compile_definitions(rbx_offsets_core PUBLIC RBX_HAVE_CURL=1)
    message(STATUS "offsets: libcurl found (cross-reference enabled)")
else()
    message(STATUS "offsets: libcurl not found (cross-reference disabled)")
endif()

add_executable(dump_offsets dump_offsets.cpp)
target_link_libraries(dump_offsets PRIVATE rbx_offsets_core /usr/lib64/libcurl.so.4)
