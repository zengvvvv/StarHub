option(WITH_PERF_TOOL "Build perf-tool" OFF)
option(BUILD_SHARED "Build Shared" OFF)
option(BUILD_STATIC "Build Static" ON)
option(BUILD_TESTS "Build Tests" OFF)

add_subdirectory(zeromq-4.3.5)

# We also need C++ bindings from cppzmq
# But cppzmq is header-only usually, or just headers.
# Let's copy both zeromq headers and cppzmq headers to include/third/zeromq

add_custom_target(install_zeromq_headers
    COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_SOURCE_DIR}/include/third/zeromq
    COMMAND ${CMAKE_COMMAND} -E copy_directory
    ${CMAKE_CURRENT_SOURCE_DIR}/zeromq-4.3.5/include
    ${CMAKE_SOURCE_DIR}/include/third/zeromq
    # Copy cppzmq headers individually since it's not in a clean include dir structure in source
    COMMAND ${CMAKE_COMMAND} -E copy
    ${CMAKE_CURRENT_SOURCE_DIR}/cppzmq-4.11.0/zmq.hpp
    ${CMAKE_SOURCE_DIR}/include/third/zeromq/zmq.hpp
    COMMAND ${CMAKE_COMMAND} -E copy
    ${CMAKE_CURRENT_SOURCE_DIR}/cppzmq-4.11.0/zmq_addon.hpp
    ${CMAKE_SOURCE_DIR}/include/third/zeromq/zmq_addon.hpp
    COMMENT "Copying ZeroMQ and cppzmq headers to include/third/zeromq"
)

if(TARGET libzmq)
    add_dependencies(libzmq install_zeromq_headers)
endif()

if(TARGET libzmq-static)
    add_dependencies(libzmq-static install_zeromq_headers)
endif()
