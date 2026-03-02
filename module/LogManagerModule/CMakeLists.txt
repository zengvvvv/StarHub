add_library(LogManagerModule SHARED LogManagerModule.cpp)
target_link_libraries(LogManagerModule
    libzmq
    spdlog
    pubsub
    baseutil
    modulecore
)
target_include_directories(LogManagerModule PUBLIC 
    ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/include/third/zeromq
)
