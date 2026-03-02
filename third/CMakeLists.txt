list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")

include(SpdlogConfig)
include(ZeroMQConfig)
include(GTestConfig)
include(SonicCppConfig)
include(ShineSerialConfig)
include(OpenSSLConfig)
include(LibSSH2Config)

add_custom_target(third_party_all ALL
    DEPENDS spdlog libzmq-static gtest sonic shine_serial install_openssl install_libssh2
)
