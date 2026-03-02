# LibSSH2 Config
# 负责 LibSSH2 的查找、配置、编译和安装

set(LIBSSH2_SOURCE_DIR "${CMAKE_SOURCE_DIR}/third/libssh2-1.11.1")
set(LIBSSH2_INSTALL_DIR "${CMAKE_BINARY_DIR}/libssh2_install")
set(LIBSSH2_INCLUDE_DIR "${LIBSSH2_INSTALL_DIR}/include")
set(LIBSSH2_LIB_DIR "${LIBSSH2_INSTALL_DIR}/lib")

# 检查源码是否存在
if(EXISTS "${LIBSSH2_SOURCE_DIR}/src/CMakeLists.txt")
    # 强制设置 BUILD_SHARED_LIBS 为 ON，确保生成动态库
    set(BUILD_SHARED_LIBS ON CACHE BOOL "Build Shared Libraries" FORCE)
    
    # 设置安装前缀
    set(CMAKE_INSTALL_PREFIX "${LIBSSH2_INSTALL_DIR}" CACHE PATH "Install Prefix" FORCE)
    
    # 如果使用本地 OpenSSL，需要绕过 LibSSH2 内部的 find_package
    if(USE_LOCAL_OPENSSL)
        message(STATUS "Configuring LibSSH2 with local OpenSSL...")
        
        # 1. 禁用 LibSSH2 内部的 find_package(OpenSSL)
        # set(CMAKE_DISABLE_FIND_PACKAGE_OpenSSL TRUE)
        # 移除禁用，因为 LibSSH2 使用了 REQUIRED。
        # 我们通过 third/cmake/FindOpenSSL.cmake 来接管 find_package(OpenSSL)
        
        # 2. 手动设置 LibSSH2 所需的 OpenSSL 变量
        # 参考 LibSSH2 CMakeLists.txt 中 if(OPENSSL_FOUND) 块的逻辑
        set(CRYPTO_BACKEND "OpenSSL" CACHE STRING "Crypto Backend" FORCE)
        set(CRYPTO_BACKEND_DEFINE "LIBSSH2_OPENSSL" CACHE STRING "Crypto Backend Define" FORCE)
        set(CRYPTO_BACKEND_INCLUDE_DIR "${OPENSSL_INCLUDE_DIR}" CACHE PATH "Crypto Backend Include Dir" FORCE)
        
        # LibSSH2 会 append 到 LIBSSH2_LIBS，我们需要初始化它或确保它包含 OpenSSL::Crypto
        # 注意：LibSSH2 的 CMakeLists.txt 会尝试 link_libraries(${LIBSSH2_LIBS})
        set(LIBSSH2_LIBS OpenSSL::Crypto OpenSSL::SSL CACHE STRING "LibSSH2 Libs" FORCE)
        
        # PC 文件需求
        set(LIBSSH2_PC_REQUIRES_PRIVATE "libcrypto" CACHE STRING "PC Requires" FORCE)
    endif()

    # 添加子目录进行构建
    add_subdirectory("${LIBSSH2_SOURCE_DIR}" "${CMAKE_BINARY_DIR}/third/libssh2" EXCLUDE_FROM_ALL)

    # 定义安装目标
    # 注意：LibSSH2 的 CMakeLists.txt 已经定义了 install 目标，但我们需要确保它依赖于 OpenSSL
    if(TARGET install_openssl)
        # libssh2 定义了 libssh2_shared 和 libssh2_static 目标
        if(TARGET libssh2_shared)
            add_dependencies(libssh2_shared install_openssl)
        endif()
        if(TARGET libssh2_static)
            add_dependencies(libssh2_static install_openssl)
        endif()
    endif()

    # 创建一个自定义目标来触发安装
    # 由于我们用了 EXCLUDE_FROM_ALL，需要手动触发
    set(LIBSSH2_TARGETS libssh2_shared)
    if(TARGET libssh2_static)
        list(APPEND LIBSSH2_TARGETS libssh2_static)
    endif()

    add_custom_target(install_libssh2 ALL
        DEPENDS ${LIBSSH2_TARGETS}
        COMMAND ${CMAKE_COMMAND} --install "${CMAKE_BINARY_DIR}/third/libssh2" --prefix "${LIBSSH2_INSTALL_DIR}"
        COMMENT "Installing LibSSH2..."
    )
    
    # 拷贝头文件到 include/third/libssh2
    add_custom_command(TARGET install_libssh2 POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_SOURCE_DIR}/include/third/libssh2"
        COMMAND ${CMAKE_COMMAND} -E copy_directory "${LIBSSH2_INCLUDE_DIR}/" "${CMAKE_SOURCE_DIR}/include/third/libssh2/"
        COMMENT "Copying LibSSH2 headers to include/third/libssh2"
    )

else()
    message(FATAL_ERROR "LibSSH2 source not found at ${LIBSSH2_SOURCE_DIR}")
endif()
