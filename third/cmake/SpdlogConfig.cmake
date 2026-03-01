set(SPDLOG_SOURCE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/spdlog-1.17.0)

# Define spdlog library
add_library(spdlog STATIC
    ${SPDLOG_SOURCE_DIR}/src/spdlog.cpp
    ${SPDLOG_SOURCE_DIR}/src/stdout_sinks.cpp
    ${SPDLOG_SOURCE_DIR}/src/color_sinks.cpp
    ${SPDLOG_SOURCE_DIR}/src/file_sinks.cpp
    ${SPDLOG_SOURCE_DIR}/src/async.cpp
    ${SPDLOG_SOURCE_DIR}/src/cfg.cpp
)

target_include_directories(spdlog PUBLIC ${SPDLOG_SOURCE_DIR}/include)
target_compile_definitions(spdlog PUBLIC SPDLOG_COMPILED_LIB)

# Install rule
add_custom_target(install_spdlog ALL
    COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_SOURCE_DIR}/include/third/spdlog
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${SPDLOG_SOURCE_DIR}/include/spdlog
        ${CMAKE_SOURCE_DIR}/include/third/spdlog
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        $<TARGET_FILE:spdlog>
        ${CMAKE_BINARY_DIR}/lib/$<TARGET_FILE_NAME:spdlog>
    COMMENT "Installing Spdlog artifacts"
)

add_dependencies(install_spdlog spdlog)
