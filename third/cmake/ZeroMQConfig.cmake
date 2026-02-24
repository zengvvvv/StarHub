# ZeroMQ配置模块
# 用于配置和构建ZeroMQ库

# 构建ZeroMQ的函数
function(build_zeromq)
    # 设置ZeroMQ源码目录
    set(ZEROMQ_SOURCE_DIR "${CMAKE_SOURCE_DIR}/third/zeromq-4.3.5")
    
    # 设置ZeroMQ构建目录
    set(ZEROMQ_BUILD_DIR "${CMAKE_BINARY_DIR}/third-build/zeromq")
    
    # 确保构建目录存在
    file(REMOVE_RECURSE ${ZEROMQ_BUILD_DIR})
    file(MAKE_DIRECTORY ${ZEROMQ_BUILD_DIR})
    
    # 配置ZeroMQ构建
    message(STATUS "Configuring ZeroMQ...")
    execute_process(
        COMMAND ${CMAKE_COMMAND} 
            -G "MinGW Makefiles"
            -DCMAKE_BUILD_TYPE=Release
            -DBUILD_TESTS=OFF
            -DENABLE_DRAFTS=OFF
            -DCMAKE_INSTALL_PREFIX=${CMAKE_BINARY_DIR}/third/zeromq
            ${ZEROMQ_SOURCE_DIR}
        WORKING_DIRECTORY ${ZEROMQ_BUILD_DIR}
        RESULT_VARIABLE ZEROMQ_CONFIG_RESULT
    )
    
    if(NOT ZEROMQ_CONFIG_RESULT EQUAL 0)
        message(FATAL_ERROR "Failed to configure ZeroMQ")
    endif()
    
    # 构建ZeroMQ
    message(STATUS "Building ZeroMQ...")
    execute_process(
        COMMAND ${CMAKE_COMMAND} --build . --config Release
        WORKING_DIRECTORY ${ZEROMQ_BUILD_DIR}
        RESULT_VARIABLE ZEROMQ_BUILD_RESULT
    )
    
    if(NOT ZEROMQ_BUILD_RESULT EQUAL 0)
        message(FATAL_ERROR "Failed to build ZeroMQ")
    endif()
    
    # 安装ZeroMQ
    message(STATUS "Installing ZeroMQ...")
    execute_process(
        COMMAND ${CMAKE_COMMAND} --build . --target install
        WORKING_DIRECTORY ${ZEROMQ_BUILD_DIR}
        RESULT_VARIABLE ZEROMQ_INSTALL_RESULT
    )
    
    if(NOT ZEROMQ_INSTALL_RESULT EQUAL 0)
        message(FATAL_ERROR "Failed to install ZeroMQ")
    endif()
    
    message(STATUS "ZeroMQ build and install completed")
endfunction()
