project(App)

set(CMAKE_CXX_STANDARD 14)

include_directories(
    ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/common
)

add_executable(app main.cpp)

target_link_libraries(app
    baseutil
    modulecore
    libssh2_static
    OpenSSL::SSL
    OpenSSL::Crypto
    libzmq-static
    pthread
    dl
)

install(TARGETS app DESTINATION bin)
