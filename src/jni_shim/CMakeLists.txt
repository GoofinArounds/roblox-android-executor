add_library(jni_shim STATIC
    jni_shim.cpp
)

target_include_directories(jni_shim PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/jni
)
