cmake_minimum_required(VERSION 3.10)
project(TreaProject)

set(CMAKE_CXX_STANDARD 14)

# Output directories
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# Include directories
include_directories(
    ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/common
)

# Third party
add_subdirectory(third)

# Common libraries
add_subdirectory(common/baseutil)
add_subdirectory(common/modulecore)
add_subdirectory(common/pubsub)

# Modules
add_subdirectory(module/WatchdogModule)
add_subdirectory(module/TopicManagerModule)
add_subdirectory(module/ConfigManagerModule)
add_subdirectory(module/VersionUpdateModule)

# Apps
add_subdirectory(app/app)
add_subdirectory(app/test)
