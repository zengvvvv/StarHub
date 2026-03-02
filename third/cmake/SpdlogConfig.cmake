set(SPDLOG_BUILD_SHARED OFF CACHE BOOL "Build spdlog as shared lib" FORCE)
set(CMAKE_POSITION_INDEPENDENT_CODE ON CACHE BOOL "Build with -fPIC" FORCE)

add_subdirectory(spdlog-1.17.0)

add_custom_target(install_spdlog_headers
    COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_SOURCE_DIR}/include/third/spdlog
    COMMAND ${CMAKE_COMMAND} -E copy_directory
    ${CMAKE_CURRENT_SOURCE_DIR}/spdlog-1.17.0/include/spdlog
    ${CMAKE_SOURCE_DIR}/include/third/spdlog
    COMMENT "Copying spdlog headers to include/third/spdlog"
)

add_dependencies(spdlog install_spdlog_headers)
