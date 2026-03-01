cmake_minimum_required(VERSION 3.16)
project(QtModuleFramework)

# Set global output directories
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

# Ensure include directories are available globally
include_directories(${CMAKE_SOURCE_DIR}/include)
include_directories(${CMAKE_SOURCE_DIR}/include/third) 

# Add subdirectories
add_subdirectory(third)
# add_subdirectory(common)
# add_subdirectory(module)
# add_subdirectory(app)
