# ZeroMQ Config

# Build libzmq
set(ZMQ_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(WITH_PERF_TOOL OFF CACHE BOOL "" FORCE)
set(ZMQ_BUILD_FRAMEWORK OFF CACHE BOOL "" FORCE)
set(WITH_DOCS OFF CACHE BOOL "" FORCE)

add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/zeromq-4.3.5)

# Build cppzmq
set(CPPZMQ_BUILD_TESTS OFF CACHE BOOL "" FORCE)
add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/cppzmq-4.11.0)

# Install headers and libs
add_custom_target(install_zeromq ALL
    COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_SOURCE_DIR}/include/third/zeromq
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CMAKE_CURRENT_SOURCE_DIR}/zeromq-4.3.5/include/zmq.h
        ${CMAKE_SOURCE_DIR}/include/third/zeromq/zmq.h
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CMAKE_CURRENT_SOURCE_DIR}/zeromq-4.3.5/include/zmq_utils.h
        ${CMAKE_SOURCE_DIR}/include/third/zeromq/zmq_utils.h
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CMAKE_CURRENT_SOURCE_DIR}/cppzmq-4.11.0/zmq.hpp
        ${CMAKE_SOURCE_DIR}/include/third/zeromq/zmq.hpp
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CMAKE_CURRENT_SOURCE_DIR}/cppzmq-4.11.0/zmq_addon.hpp
        ${CMAKE_SOURCE_DIR}/include/third/zeromq/zmq_addon.hpp
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        $<TARGET_FILE:libzmq>
        ${CMAKE_BINARY_DIR}/lib/$<TARGET_FILE_NAME:libzmq>
    COMMENT "Installing ZeroMQ artifacts"
)
