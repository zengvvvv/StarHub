
set(TARGET VersionUpdateModule)

add_library(${TARGET} SHARED
    VersionUpdateModule.cpp
)

target_include_directories(${TARGET} PRIVATE
    ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/common
    ${CMAKE_SOURCE_DIR}/third/sonic-cpp-1.0.2/include
    ${CMAKE_SOURCE_DIR}/include/zeromq
)

target_link_libraries(${TARGET} PRIVATE
    modulecore
    baseutil
    ${CMAKE_BINARY_DIR}/lib/libzmq.so
)

# Sonic-cpp requires SIMD flags
if(CMAKE_SYSTEM_PROCESSOR MATCHES "x86_64")
    target_compile_options(${TARGET} PRIVATE -msse4.2 -mpclmul)
endif()
