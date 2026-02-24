# cppzmq配置模块
# 用于配置和构建cppzmq库

# 构建cppzmq的函数
function(build_cppzmq)
    # 设置cppzmq源码目录
    set(CPPZMQ_SOURCE_DIR "${CMAKE_SOURCE_DIR}/third/cppzmq-4.11.0")
    
    # 设置cppzmq构建目录
    set(CPPZMQ_BUILD_DIR "${CMAKE_BINARY_DIR}/third-build/cppzmq")
    
    # 确保构建目录存在
    file(REMOVE_RECURSE ${CPPZMQ_BUILD_DIR})
    file(MAKE_DIRECTORY ${CPPZMQ_BUILD_DIR})
    
    # 配置cppzmq构建
    message(STATUS "Configuring cppzmq...")
    execute_process(
        COMMAND ${CMAKE_COMMAND} 
            -G "MinGW Makefiles"
            -DCMAKE_BUILD_TYPE=Release
            -DCPPZMQ_BUILD_TESTS=OFF
            -DZeroMQ_DIR=${CMAKE_BINARY_DIR}/third/zeromq/lib/cmake/ZeroMQ
            -DCMAKE_INSTALL_PREFIX=${CMAKE_BINARY_DIR}/third/cppzmq
            ${CPPZMQ_SOURCE_DIR}
        WORKING_DIRECTORY ${CPPZMQ_BUILD_DIR}
        RESULT_VARIABLE CPPZMQ_CONFIG_RESULT
    )
    
    if(NOT CPPZMQ_CONFIG_RESULT EQUAL 0)
        message(FATAL_ERROR "Failed to configure cppzmq")
    endif()
    
    # 构建cppzmq
    message(STATUS "Building cppzmq...")
    execute_process(
        COMMAND ${CMAKE_COMMAND} --build . --config Release
        WORKING_DIRECTORY ${CPPZMQ_BUILD_DIR}
        RESULT_VARIABLE CPPZMQ_BUILD_RESULT
    )
    
    if(NOT CPPZMQ_BUILD_RESULT EQUAL 0)
        message(FATAL_ERROR "Failed to build cppzmq")
    endif()
    
    # 安装cppzmq
    message(STATUS "Installing cppzmq...")
    execute_process(
        COMMAND ${CMAKE_COMMAND} --build . --target install
        WORKING_DIRECTORY ${CPPZMQ_BUILD_DIR}
        RESULT_VARIABLE CPPZMQ_INSTALL_RESULT
    )
    
    if(NOT CPPZMQ_INSTALL_RESULT EQUAL 0)
        message(FATAL_ERROR "Failed to install cppzmq")
    endif()
    
    message(STATUS "cppzmq build and install completed")
endfunction()
