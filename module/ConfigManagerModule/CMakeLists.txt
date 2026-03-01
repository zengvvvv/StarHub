add_library(ConfigManagerModule SHARED
    ConfigManagerModule.cpp
)

target_include_directories(ConfigManagerModule PRIVATE 
    ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/common
    ${CMAKE_SOURCE_DIR}/third/sonic-cpp-1.0.2/include
)

target_link_libraries(ConfigManagerModule PRIVATE
    baseutil
    modulecore
)

# Link ZMQ if available
if(EXISTS ${CMAKE_BINARY_DIR}/lib/libzmq.a)
    target_include_directories(ConfigManagerModule PRIVATE
        ${CMAKE_SOURCE_DIR}/third/cppzmq-4.11.0
        ${CMAKE_BINARY_DIR}/third/cppzmq/include
        ${CMAKE_BINARY_DIR}/third/zeromq/include
        ${CMAKE_SOURCE_DIR}/include/zeromq
    )
    target_link_libraries(ConfigManagerModule PRIVATE ${CMAKE_BINARY_DIR}/lib/libzmq.a)
endif()
