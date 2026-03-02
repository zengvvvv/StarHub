list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")

include(SpdlogConfig)
include(ZeroMQConfig)
include(GTestConfig)
include(SonicCppConfig)
include(ShineSerialConfig)
include(LibSSH2Config)

add_custom_target(third_party_all ALL
    DEPENDS spdlog libzmq gtest sonic shine_serial install_libssh2
)
