add_library(baseutil SHARED
    Logger.cpp
    JsonWrapper.cpp
    Config.cpp
)
target_include_directories(baseutil PUBLIC 
    ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/include/third
)
# sonic-cpp is now in include/third/sonic
target_compile_options(baseutil PRIVATE -mavx2 -mpclmul -mbmi)
target_link_libraries(baseutil PRIVATE pthread)
