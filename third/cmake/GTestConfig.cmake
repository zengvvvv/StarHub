# GTest Config
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)

add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/googletest)

add_custom_target(install_gtest ALL
    COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_SOURCE_DIR}/include/third/gtest
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_CURRENT_SOURCE_DIR}/googletest/googletest/include/gtest
        ${CMAKE_SOURCE_DIR}/include/third/gtest
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        $<TARGET_FILE:gtest>
        ${CMAKE_BINARY_DIR}/lib/$<TARGET_FILE_NAME:gtest>
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        $<TARGET_FILE:gtest_main>
        ${CMAKE_BINARY_DIR}/lib/$<TARGET_FILE_NAME:gtest_main>
    COMMENT "Installing GTest artifacts"
)
