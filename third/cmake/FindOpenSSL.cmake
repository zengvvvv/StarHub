# FindOpenSSL.cmake
# 自定义 OpenSSL 查找模块
# 如果 USE_LOCAL_OPENSSL 为 TRUE，则直接返回本地构建配置
# 否则代理给系统 FindOpenSSL

if(USE_LOCAL_OPENSSL)
    message(STATUS "FindOpenSSL: Using local OpenSSL build configuration.")
    set(OPENSSL_FOUND TRUE)
    set(OpenSSL_FOUND TRUE)
    
    # 这些变量已经在 OpenSSLConfig.cmake 中设置，这里确保它们被 find_package 可见
    # 但 find_package(MODULE) 不会自动传递变量，除非我们在 Module 中设置
    
    # 重新设置变量以防万一
    set(OPENSSL_INCLUDE_DIR "${CMAKE_BINARY_DIR}/openssl_install/include")
    set(OPENSSL_CRYPTO_LIBRARY "${CMAKE_BINARY_DIR}/openssl_install/lib/libcrypto.a")
    set(OPENSSL_SSL_LIBRARY "${CMAKE_BINARY_DIR}/openssl_install/lib/libssl.a")
    set(OPENSSL_LIBRARIES OpenSSL::SSL OpenSSL::Crypto)
    set(OPENSSL_VERSION "1.1.1w")
    
    # 确保 Imported Targets 存在 (OpenSSLConfig.cmake 应该已经创建了，但为了保险)
    if(NOT TARGET OpenSSL::Crypto)
        add_library(OpenSSL::Crypto UNKNOWN IMPORTED)
        set_target_properties(OpenSSL::Crypto PROPERTIES
            IMPORTED_LOCATION "${OPENSSL_CRYPTO_LIBRARY}"
            INTERFACE_INCLUDE_DIRECTORIES "${OPENSSL_INCLUDE_DIR}"
        )
    endif()

    if(NOT TARGET OpenSSL::SSL)
        add_library(OpenSSL::SSL UNKNOWN IMPORTED)
        set_target_properties(OpenSSL::SSL PROPERTIES
            IMPORTED_LOCATION "${OPENSSL_SSL_LIBRARY}"
            INTERFACE_INCLUDE_DIRECTORIES "${OPENSSL_INCLUDE_DIR}"
        )
    endif()

else()
    message(STATUS "FindOpenSSL: Delegating to system FindOpenSSL...")
    # 移除当前目录从 CMAKE_MODULE_PATH 以避免递归 (虽然 include 直接指定文件路径不需要，但为了安全)
    # 直接包含系统模块
    include("${CMAKE_ROOT}/Modules/FindOpenSSL.cmake")
endif()
