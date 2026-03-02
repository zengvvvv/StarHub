# OpenSSL Config
# 负责 OpenSSL 的查找、配置、编译和安装

set(OPENSSL_SOURCE_DIR "${CMAKE_SOURCE_DIR}/third/OpenSSL_1_1_1w")
set(OPENSSL_INSTALL_DIR "${CMAKE_BINARY_DIR}/openssl_install")
set(OPENSSL_INCLUDE_DIR "${OPENSSL_INSTALL_DIR}/include")
set(OPENSSL_LIB_DIR "${OPENSSL_INSTALL_DIR}/lib")
set(OPENSSL_CRYPTO_LIB "${OPENSSL_LIB_DIR}/libcrypto.a")
set(OPENSSL_SSL_LIB "${OPENSSL_LIB_DIR}/libssl.a")

# 优先使用本地源码构建，以确保版本一致性和可控性
if(EXISTS "${OPENSSL_SOURCE_DIR}/config")
    message(STATUS "Found local OpenSSL source. Configuring local build...")
    
    # 1. 定义构建目标 (Build Time)
    add_custom_command(
        OUTPUT "${OPENSSL_CRYPTO_LIB}" "${OPENSSL_SSL_LIB}" "${OPENSSL_INCLUDE_DIR}/openssl/opensslconf.h"
        # 配置 (合并 mkdir, cd, config 以确保顺序和环境)
        COMMAND mkdir -p "${CMAKE_BINARY_DIR}/openssl_build" && cd "${CMAKE_BINARY_DIR}/openssl_build" && sh ${OPENSSL_SOURCE_DIR}/config
                --prefix=${OPENSSL_INSTALL_DIR}
                --openssldir=${OPENSSL_INSTALL_DIR}
                no-shared no-tests -fPIC
        # 编译
        COMMAND make -C "${CMAKE_BINARY_DIR}/openssl_build" -j4
        # 安装
        COMMAND make -C "${CMAKE_BINARY_DIR}/openssl_build" install_sw
        COMMENT "Building and Installing OpenSSL..."
        VERBATIM
    )

    add_custom_target(install_openssl ALL
        DEPENDS "${OPENSSL_CRYPTO_LIB}" "${OPENSSL_SSL_LIB}" "${OPENSSL_INCLUDE_DIR}/openssl/opensslconf.h"
        COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_SOURCE_DIR}/include/third/openssl"
        COMMAND ${CMAKE_COMMAND} -E copy_directory "${OPENSSL_INCLUDE_DIR}/openssl" "${CMAKE_SOURCE_DIR}/include/third/openssl"
        COMMENT "Copying OpenSSL headers to include/third/openssl"
    )
    
    # 2. 预创建目录以满足 CMake 验证 (Configure Time)
    # 必须创建 include 目录，否则 IMPORTED target 的 INTERFACE_INCLUDE_DIRECTORIES 会报错
    file(MAKE_DIRECTORY "${OPENSSL_INCLUDE_DIR}")
    
    # 3. 定义 IMPORTED Targets 供下游使用
    if(NOT TARGET OpenSSL::Crypto)
        add_library(OpenSSL::Crypto UNKNOWN IMPORTED GLOBAL)
        set_target_properties(OpenSSL::Crypto PROPERTIES
            IMPORTED_LOCATION "${OPENSSL_CRYPTO_LIB}"
            INTERFACE_INCLUDE_DIRECTORIES "${OPENSSL_INCLUDE_DIR}"
        )
        add_dependencies(OpenSSL::Crypto install_openssl)
    endif()
    
    if(NOT TARGET OpenSSL::SSL)
        add_library(OpenSSL::SSL UNKNOWN IMPORTED GLOBAL)
        set_target_properties(OpenSSL::SSL PROPERTIES
            IMPORTED_LOCATION "${OPENSSL_SSL_LIB}"
            INTERFACE_INCLUDE_DIRECTORIES "${OPENSSL_INCLUDE_DIR}"
        )
        add_dependencies(OpenSSL::SSL install_openssl)
    endif()

    # 4. 导出变量
    set(OPENSSL_FOUND TRUE CACHE BOOL "OpenSSL Found" FORCE)
    set(OPENSSL_INCLUDE_DIR "${OPENSSL_INCLUDE_DIR}" CACHE PATH "OpenSSL Include Dir" FORCE)
    set(OPENSSL_CRYPTO_LIBRARY "${OPENSSL_CRYPTO_LIB}" CACHE FILEPATH "OpenSSL Crypto Lib" FORCE)
    set(OPENSSL_SSL_LIBRARY "${OPENSSL_SSL_LIB}" CACHE FILEPATH "OpenSSL SSL Lib" FORCE)
    set(OPENSSL_LIBRARIES OpenSSL::SSL OpenSSL::Crypto CACHE STRING "OpenSSL Libraries" FORCE)
    set(OPENSSL_ROOT_DIR "${OPENSSL_INSTALL_DIR}" CACHE PATH "OpenSSL Root Dir" FORCE)
    
    # 标记使用本地 OpenSSL，供 LibSSH2Config 使用
    set(USE_LOCAL_OPENSSL TRUE CACHE BOOL "Using Local OpenSSL" FORCE)

    message(STATUS "OpenSSL will be built from source.")

else()
    # 尝试查找系统 OpenSSL
    find_package(OpenSSL QUIET)
    if(OPENSSL_FOUND)
        message(STATUS "Found System OpenSSL: ${OPENSSL_INCLUDE_DIR} ${OPENSSL_LIBRARIES}")
        set(USE_LOCAL_OPENSSL FALSE CACHE BOOL "Using Local OpenSSL" FORCE)
        add_custom_target(install_openssl) # 空目标
    else()
         message(FATAL_ERROR "OpenSSL source not found at ${OPENSSL_SOURCE_DIR} and system OpenSSL not found.")
    endif()
endif()
