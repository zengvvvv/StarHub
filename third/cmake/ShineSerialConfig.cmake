# ShineSerial Config (Header Only)

add_custom_target(install_shine ALL
    COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_SOURCE_DIR}/include/third
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CMAKE_CURRENT_SOURCE_DIR}/shine_serial/shine_serial.hpp
        ${CMAKE_SOURCE_DIR}/include/third/shine_serial.hpp
    COMMENT "Installing ShineSerial header"
)
