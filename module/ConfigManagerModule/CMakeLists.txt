project(ConfigManagerModule)

set(CMAKE_CXX_STANDARD 17)

# Sonic-cpp requires SIMD flags
if(CMAKE_SYSTEM_PROCESSOR MATCHES "x86_64")
    add_compile_options(-msse4.2 -mpclmul)
endif()

file(GLOB SOURCES "*.cpp")

add_library(ConfigManagerModule SHARED ${SOURCES})

target_include_directories(ConfigManagerModule PRIVATE 
    ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/common
    ${CMAKE_SOURCE_DIR}/third/sonic-cpp-1.0.2/include
    ${CMAKE_SOURCE_DIR}/include/zeromq
)

target_link_libraries(ConfigManagerModule 
    PRIVATE 
    modulecore 
    baseutil 
    ${CMAKE_BINARY_DIR}/lib/libzmq.so
)
