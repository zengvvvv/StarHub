# LibSSH2 Config
set(BUILD_SHARED_LIBS ON CACHE BOOL "" FORCE)
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_TESTING OFF CACHE BOOL "" FORCE)
set(ENABLE_ZLIB_COMPRESSION OFF CACHE BOOL "" FORCE)

find_package(OpenSSL QUIET)

if(OPENSSL_FOUND)
    set(CRYPTO_BACKEND "OpenSSL" CACHE STRING "" FORCE)
    # Avoid searching for OpenSSL if not needed or assume it is present
    # For now, let's try to add subdirectory and see if it configures
    
    add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/libssh2-1.11.1)
    
    add_custom_target(install_libssh2 ALL
        COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_SOURCE_DIR}/include/third/libssh2
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_CURRENT_SOURCE_DIR}/libssh2-1.11.1/include
            ${CMAKE_SOURCE_DIR}/include/third/libssh2
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_FILE:libssh2>
            ${CMAKE_BINARY_DIR}/lib/$<TARGET_FILE_NAME:libssh2>
        COMMENT "Installing LibSSH2 artifacts"
    )
else()
    message(WARNING "OpenSSL not found. LibSSH2 will NOT be built. Please install libssl-dev to enable LibSSH2.")
    add_custom_target(install_libssh2) # Dummy target to satisfy dependencies
endif()
