# set(BUILD_UNITTEST OFF CACHE BOOL "Build unittest" FORCE)
# set(BUILD_FUZZ OFF CACHE BOOL "Build fuzz" FORCE)
# set(BUILD_BENCH OFF CACHE BOOL "Build benchmark" FORCE)

# add_subdirectory(sonic-cpp-1.0.2) # Skip building unittests/benchmarks

# Create interface target if not exists
if(NOT TARGET sonic)
    add_library(sonic INTERFACE)
    target_include_directories(sonic INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/sonic-cpp-1.0.2/include)
endif()

add_custom_target(install_sonic_headers
    COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_SOURCE_DIR}/include/third/sonic
    COMMAND ${CMAKE_COMMAND} -E copy_directory
    ${CMAKE_CURRENT_SOURCE_DIR}/sonic-cpp-1.0.2/include/sonic
    ${CMAKE_SOURCE_DIR}/include/third/sonic
    COMMENT "Copying Sonic-cpp headers to include/third/sonic"
)

add_dependencies(sonic install_sonic_headers)
