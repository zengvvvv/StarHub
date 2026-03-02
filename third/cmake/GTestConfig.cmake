set(BUILD_GMOCK OFF CACHE BOOL "Build gmock" FORCE)
set(INSTALL_GTEST OFF CACHE BOOL "Install gtest" FORCE)

add_subdirectory(googletest)

add_custom_target(install_gtest_headers
    COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_SOURCE_DIR}/include/third/gtest
    COMMAND ${CMAKE_COMMAND} -E copy_directory
    ${CMAKE_CURRENT_SOURCE_DIR}/googletest/googletest/include/gtest
    ${CMAKE_SOURCE_DIR}/include/third/gtest
    COMMENT "Copying GTest headers to include/third/gtest"
)

add_dependencies(gtest install_gtest_headers)
