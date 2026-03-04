
project(QtModuleFrameworkApp)

# 定义可执行文件
add_executable(app main.cpp)

# 包含头文件路径
target_include_directories(app PRIVATE
    ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/include/third
)

# 链接第三方库
# 注意：OpenSSL::SSL 和 OpenSSL::Crypto 是在 OpenSSLConfig.cmake 中定义的 IMPORTED target
# libssh2_static 是在 LibSSH2Config.cmake 中定义的
# libzmq-static 是在 ZeroMQConfig.cmake 中定义的 (假设是这个名字，或者 libzmq)

# 查找依赖库 (虽然 third/CMakeLists.txt 已经处理了构建，但在 app 中引用需要确保可见性)
# 这里假设 root CMakeLists.txt 已经 add_subdirectory(third)

target_link_libraries(app PRIVATE
    baseutil
    modulecore
    libssh2_static
    OpenSSL::SSL
    OpenSSL::Crypto
    libzmq-static
    pthread
    dl
)

# 安装规则
install(TARGETS app DESTINATION bin)
