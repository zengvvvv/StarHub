cmake_minimum_required(VERSION 3.10)

# Add source files
add_library(baseutil SHARED
    Logger.cpp
    Config.cpp
    JsonWrapper.cpp
    Thread.cpp
)

# Include directories
target_include_directories(baseutil PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/../../include
    ${CMAKE_CURRENT_SOURCE_DIR}/../../include/baseutil
    ${CMAKE_CURRENT_SOURCE_DIR}/../../include/third
    ${CMAKE_CURRENT_SOURCE_DIR}/../../include/third/zeromq
)

# Add compile options for Sonic-CPP
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(baseutil PRIVATE -msse4.2 -mpclmul)
endif()

# Link dependencies
target_link_libraries(baseutil PUBLIC
    spdlog
    sonic
    libzmq-static
)

# Installation rules
install(TARGETS baseutil DESTINATION lib)
