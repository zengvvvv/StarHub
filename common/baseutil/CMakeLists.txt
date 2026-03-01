add_library(baseutil SHARED
    Logger.cpp
    JsonWrapper.cpp
    Config.cpp
)
target_include_directories(baseutil PUBLIC ${CMAKE_SOURCE_DIR}/include)
target_include_directories(baseutil PRIVATE ${CMAKE_SOURCE_DIR}/third/sonic-cpp-1.0.2/include)
target_compile_options(baseutil PRIVATE -mavx2 -mpclmul -mbmi)
target_link_libraries(baseutil PRIVATE pthread)
