# SonicCpp Config (Header Only)

add_custom_target(install_sonic ALL
    COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_SOURCE_DIR}/include/third/sonic
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_CURRENT_SOURCE_DIR}/sonic-cpp-1.0.2/include/sonic
        ${CMAKE_SOURCE_DIR}/include/third/sonic
    COMMENT "Installing SonicCpp headers"
)
