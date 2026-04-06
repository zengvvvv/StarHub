project(QtModuleFrameworkApp)

# Aggregate app subdirectories the same way as common/.
add_subdirectory(app)
add_subdirectory(TopicManagerService)
add_subdirectory(ZmqTest)

if(BUILD_TESTING AND TARGET gtest)
    add_subdirectory(test)
else()
    message(STATUS "Skip app/test: enable BUILD_TESTING and gtest first")
endif()
