add_library(datatypes INTERFACE)

# Add include directories for datatypes interface
target_include_directories(datatypes INTERFACE
    ${CMAKE_SOURCE_DIR}/include/datatypes
    ${CMAKE_SOURCE_DIR}/third/shine_serial
)
