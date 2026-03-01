add_library(VersionUpdateModule SHARED
    VersionUpdateModule.cpp
)

target_include_directories(VersionUpdateModule PRIVATE 
    ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/common
    ${CMAKE_SOURCE_DIR}/third/sonic-cpp-1.0.2/include
)

target_link_libraries(VersionUpdateModule PRIVATE
    baseutil
    modulecore
)

if(EXISTS ${CMAKE_BINARY_DIR}/lib/libzmq.a)
    target_include_directories(VersionUpdateModule PRIVATE
        ${CMAKE_SOURCE_DIR}/third/cppzmq-4.11.0
        ${CMAKE_BINARY_DIR}/third/cppzmq/include
        ${CMAKE_BINARY_DIR}/third/zeromq/include
        ${CMAKE_SOURCE_DIR}/include/zeromq
    )
    target_link_libraries(VersionUpdateModule PRIVATE ${CMAKE_BINARY_DIR}/lib/libzmq.a)
endif()
