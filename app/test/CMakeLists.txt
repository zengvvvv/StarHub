cmake_minimum_required(VERSION 3.10)

# Set test include directories
set(TEST_INCLUDE_DIRS
    ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/common
    ${CMAKE_SOURCE_DIR}/third/sonic-cpp-1.0.2/include
    ${CMAKE_SOURCE_DIR}/third/cppzmq-4.11.0
    ${CMAKE_BINARY_DIR}/third/cppzmq/include
    ${CMAKE_BINARY_DIR}/third/zeromq/include
    ${CMAKE_SOURCE_DIR}/include/zeromq
)

# Test TopicManagerModule
add_executable(test_topic_manager test_topic_manager.cpp)
target_include_directories(test_topic_manager PRIVATE 
    ${TEST_INCLUDE_DIRS}
    ${CMAKE_SOURCE_DIR}/module/TopicManagerModule
)
target_link_libraries(test_topic_manager 
    PRIVATE 
    gtest 
    gtest_main
    TopicManagerModule
    baseutil 
    pubsub
    ${ZMQ_LIB}
)

# Test ConfigManagerModule
add_executable(test_config_manager test_config_manager.cpp)
target_include_directories(test_config_manager PRIVATE 
    ${TEST_INCLUDE_DIRS}
    ${CMAKE_SOURCE_DIR}/module/ConfigManagerModule
)
target_link_libraries(test_config_manager 
    PRIVATE 
    gtest 
    gtest_main
    ConfigManagerModule
    baseutil 
    ${ZMQ_LIB}
)

# Test VersionUpdateModule
add_executable(test_version_update test_version_update.cpp)
target_include_directories(test_version_update PRIVATE 
    ${TEST_INCLUDE_DIRS}
    ${CMAKE_SOURCE_DIR}/module/VersionUpdateModule
)
target_link_libraries(test_version_update 
    PRIVATE 
    gtest 
    gtest_main
    VersionUpdateModule
    baseutil 
    ${ZMQ_LIB}
)
