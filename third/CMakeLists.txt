# Third CMakeLists.txt
# 管理所有第三方库的编译和配置

# 设置C++标准
set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 包含各个第三方库的配置模块
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/ZeroMQConfig.cmake)
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/CppZmqConfig.cmake)

# 编译所有第三方库
build_zeromq()
build_cppzmq()

# 根据平台设置不同的库文件
if(WIN32)
    set(ZEROMQ_LIB_FILES
        ${CMAKE_BINARY_DIR}/third/zeromq/lib/libzmq.a
        ${CMAKE_BINARY_DIR}/third/zeromq/lib/libzmq.dll.a
        ${CMAKE_BINARY_DIR}/third/zeromq/bin/libzmq.dll
    )
    set(COPY_ZEROMQ_LIB_FILES
        ${CMAKE_SOURCE_DIR}/lib/libzmq.a
        ${CMAKE_SOURCE_DIR}/lib/libzmq.dll.a
        ${CMAKE_SOURCE_DIR}/lib/libzmq.dll
    )
else()
    set(ZEROMQ_LIB_FILES
        ${CMAKE_BINARY_DIR}/third/zeromq/lib/libzmq.a
        ${CMAKE_BINARY_DIR}/third/zeromq/lib/libzmq.so
    )
    set(COPY_ZEROMQ_LIB_FILES
        ${CMAKE_SOURCE_DIR}/lib/libzmq.a
        ${CMAKE_SOURCE_DIR}/lib/libzmq.so
    )
endif()

# 创建后期执行的自定义命令来复制文件
# 这将在整个构建过程结束后执行
# 根据编码规范，第三方库的头文件和库文件都应该保存到相应的目录中
add_custom_command(
    OUTPUT ${CMAKE_SOURCE_DIR}/include/zeromq/zmq.h
           ${CMAKE_SOURCE_DIR}/include/zeromq/zmq_utils.h
           ${CMAKE_SOURCE_DIR}/include/zeromq/zmq.hpp
           ${CMAKE_SOURCE_DIR}/include/zeromq/zmq_addon.hpp
           ${COPY_ZEROMQ_LIB_FILES}
    COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_SOURCE_DIR}/include/zeromq
    COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_SOURCE_DIR}/lib
    COMMAND ${CMAKE_COMMAND} -E copy
        ${CMAKE_BINARY_DIR}/third/zeromq/include/zmq.h
        ${CMAKE_SOURCE_DIR}/include/zeromq/zmq.h
    COMMAND ${CMAKE_COMMAND} -E copy
        ${CMAKE_BINARY_DIR}/third/zeromq/include/zmq_utils.h
        ${CMAKE_SOURCE_DIR}/include/zeromq/zmq_utils.h
    COMMAND ${CMAKE_COMMAND} -E copy
        ${CMAKE_BINARY_DIR}/third/cppzmq/include/zmq.hpp
        ${CMAKE_SOURCE_DIR}/include/zeromq/zmq.hpp
    COMMAND ${CMAKE_COMMAND} -E copy
        ${CMAKE_BINARY_DIR}/third/cppzmq/include/zmq_addon.hpp
        ${CMAKE_SOURCE_DIR}/include/zeromq/zmq_addon.hpp
    COMMAND ${CMAKE_COMMAND} -E copy
        ${CMAKE_BINARY_DIR}/third/zeromq/lib/libzmq.a
        ${CMAKE_SOURCE_DIR}/lib/libzmq.a
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${ZEROMQ_LIB_FILES}
        ${CMAKE_SOURCE_DIR}/lib/
    COMMENT "Copying ZeroMQ and cppzmq files to project directories"
    VERBATIM
)

# 创建自定义目标
add_custom_target(copy_zeromq_files ALL
    DEPENDS ${CMAKE_SOURCE_DIR}/include/zeromq/zmq.h
            ${CMAKE_SOURCE_DIR}/include/zeromq/zmq_utils.h
            ${CMAKE_SOURCE_DIR}/include/zeromq/zmq.hpp
            ${CMAKE_SOURCE_DIR}/include/zeromq/zmq_addon.hpp
            ${COPY_ZEROMQ_LIB_FILES}
)
