# add_subdirectory(shine_serial) # Skip building examples/tests from shine_serial

# Create interface target if not exists
if(NOT TARGET shine_serial)
    add_library(shine_serial INTERFACE)
    target_include_directories(shine_serial INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/shine_serial)
endif()

add_custom_target(install_shine_serial_headers
    COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_SOURCE_DIR}/include/third/shine_serial
    COMMAND ${CMAKE_COMMAND} -E copy
    ${CMAKE_CURRENT_SOURCE_DIR}/shine_serial/shine_serial.hpp
    ${CMAKE_SOURCE_DIR}/include/third/shine_serial/shine_serial.hpp
    COMMENT "Copying ShineSerial headers to include/third/shine_serial"
)

add_dependencies(shine_serial install_shine_serial_headers)
