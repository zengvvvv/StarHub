# 第三方库构建系统说明文档

本文档描述了 `third/` 目录下第三方库的构建和集成方式，特别是针对 OpenSSL 和 LibSSH2 的特殊处理。

## 目录结构

- `third/`: 存放第三方库源码和构建脚本
  - `CMakeLists.txt`: 第三方库的主入口，负责包含各个库的配置并定义总体构建目标 `third_party_all`。
  - `cmake/`: 存放各个库的独立 CMake 配置文件（如 `OpenSSLConfig.cmake`, `LibSSH2Config.cmake`）。
  - `OpenSSL_1_1_1w/`: OpenSSL 1.1.1w 源码目录。
  - `libssh2-1.11.1/`: LibSSH2 1.11.1 源码目录。
  - 其他库目录...

## 构建流程

所有第三方库通过 `third_party_all` 目标统一管理。构建产物（静态库/动态库）会被安装到 `build/` 目录下的特定位置，头文件会被安装到 `build/include` 或 `include/third`。

### OpenSSL 构建逻辑 (`cmake/OpenSSLConfig.cmake`)

由于 OpenSSL 使用自定义的 Configure/make 构建系统而非 CMake，我们使用 `add_custom_command` 来驱动构建过程：

1. **配置**: 运行 `config` 脚本，指定 `--prefix` 和 `--openssldir` 为 `build/openssl_install`。
2. **编译**: 执行 `make`。
3. **安装**: 执行 `make install_sw` 将库文件和头文件安装到指定目录。
4. **导入**: 创建 `OpenSSL::Crypto` 和 `OpenSSL::SSL` 的 IMPORTED Targets 供其他模块使用。
5. **头文件导出**: 构建完成后，自动将头文件从 `build/openssl_install/include/openssl` 拷贝到 `include/third/openssl`，方便主程序引用。

**注意**: 构建过程中会自动创建 `build/openssl_build` 作为中间构建目录。

### LibSSH2 构建逻辑 (`cmake/LibSSH2Config.cmake`)

LibSSH2 使用 CMake 构建，但为了链接到我们自定义构建的 OpenSSL，需要特殊配置：

1. **依赖注入**: 通过 `third/cmake/FindOpenSSL.cmake` 覆盖系统的 OpenSSL 查找逻辑，强制使用本地构建的 OpenSSL。
2. **构建**: 使用 `add_subdirectory` 将 LibSSH2 源码加入构建，但通过 `EXCLUDE_FROM_ALL` 避免默认构建。
3. **安装**: 定义 `install_libssh2` 自定义目标，依赖 `libssh2_shared` 和 `libssh2_static`，执行 `cmake --install` 将产物安装到 `build/libssh2_install`。
4. **头文件导出**: 构建完成后，自动将头文件从 `build/libssh2_install/include` 拷贝到 `include/third/libssh2`。

## 如何添加新库

1. 在 `third/` 下放置库源码。
2. 在 `third/cmake/` 下创建 `<LibraryName>Config.cmake`。
3. 在 `Config.cmake` 中定义构建逻辑（`add_subdirectory` 或 `add_custom_command`）。
4. 在 `third/CMakeLists.txt` 中 `include` 该配置文件，并将目标添加到 `third_party_all` 的 `DEPENDS` 列表中。
