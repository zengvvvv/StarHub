add_executable(test_pubsub test_pubsub.cpp)
target_link_libraries(test_pubsub PUBLIC pubsub gtest gtest_main pthread)
add_test(NAME test_pubsub COMMAND test_pubsub)

if(TARGET datatypes)
    add_executable(test_datatypes test_datatypes_main.cpp)
    target_link_libraries(test_datatypes PRIVATE datatypes)
    add_test(NAME test_datatypes COMMAND test_datatypes)
else()
    message(STATUS "Skip test_datatypes: target 'datatypes' is unavailable")
endif()

if(TARGET LogManagerModule AND TARGET TopicManagerModule)
    add_executable(test_logger test_logger.cpp)
    target_link_libraries(test_logger PUBLIC
        baseutil
        pubsub
        modulecore
        LogManagerModule
        TopicManagerModule
        gtest
        gtest_main
        pthread
    )
    add_test(NAME test_logger COMMAND test_logger)
else()
    message(STATUS "Skip test_logger: module targets are unavailable")
endif()
