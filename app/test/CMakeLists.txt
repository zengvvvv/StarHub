cmake_minimum_required(VERSION 3.16)

# Find GoogleTest
find_package(GTest REQUIRED)

# Include directories
include_directories(
    ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/include/third
    ${CMAKE_SOURCE_DIR}/include/third/zeromq
)

# Test TopicManagerClient
add_executable(test_topic_manager test_topic_manager.cpp)
target_link_libraries(test_topic_manager
    PRIVATE
    GTest::gtest
    GTest::gtest_main
    pubsub
    baseutil
    ${CMAKE_BINARY_DIR}/lib/libzmq.so
)

# Test PubSub
add_executable(test_pubsub test_pubsub.cpp)
target_link_libraries(test_pubsub
    PRIVATE
    GTest::gtest
    GTest::gtest_main
    pubsub
    baseutil
    ${CMAKE_BINARY_DIR}/lib/libzmq.so
)

# Configure SIMD flags if needed for sonic-cpp (used via headers)
if(CMAKE_SYSTEM_PROCESSOR MATCHES "x86_64")
    target_compile_options(test_topic_manager PRIVATE -msse4.2 -mpclmul)
    target_compile_options(test_pubsub PRIVATE -msse4.2 -mpclmul)
endif()
