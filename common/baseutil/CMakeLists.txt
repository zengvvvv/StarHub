add_library(baseutil SHARED
    Logger.cpp
    Config.cpp
    JsonWrapper.cpp
    JsonConfig.cpp
)
target_include_directories(baseutil PUBLIC 
    ${CMAKE_SOURCE_DIR}/include 
    ${CMAKE_SOURCE_DIR}/include/third
    ${CMAKE_SOURCE_DIR}/include/third/zeromq
)
target_link_libraries(baseutil PRIVATE spdlog ${CMAKE_BINARY_DIR}/lib/libzmq.so)
target_compile_options(baseutil PRIVATE -mavx2 -mpclmul -mbmi)
