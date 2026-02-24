add_library(baseutil STATIC
    baseutil/Logger.cpp
    baseutil/JsonConfig.cpp
)
target_include_directories(baseutil PUBLIC ${CMAKE_SOURCE_DIR}/include)
target_include_directories(baseutil PRIVATE ${CMAKE_SOURCE_DIR}/third/sonic-cpp-1.0.2/include)
target_compile_options(baseutil PRIVATE -mavx2 -mpclmul -mbmi)

add_library(pubsub STATIC
    pubsub/PubSub.cpp
    pubsub/TopicManagerClient.cpp
)
target_include_directories(pubsub PUBLIC ${CMAKE_SOURCE_DIR}/include)
target_link_libraries(pubsub PRIVATE baseutil)
target_include_directories(pubsub PRIVATE ${CMAKE_SOURCE_DIR}/third/sonic-cpp-1.0.2/include)
target_compile_options(pubsub PRIVATE -mavx2 -mpclmul -mbmi)
option(ENABLE_PUBSUB_ZMQ "Enable ZeroMQ in PubSub" OFF)
if(ENABLE_PUBSUB_ZMQ)
  target_compile_definitions(pubsub PRIVATE PUBSUB_WITH_ZMQ)
  target_include_directories(pubsub PRIVATE
    ${CMAKE_SOURCE_DIR}/third/cppzmq-4.11.0
    ${CMAKE_SOURCE_DIR}/build/third/cppzmq/include
    ${CMAKE_SOURCE_DIR}/build/third/zeromq/include
    ${CMAKE_SOURCE_DIR}/include/zeromq
  )
  target_link_libraries(pubsub PUBLIC ${CMAKE_SOURCE_DIR}/build/third/zeromq/lib/libzmq.dll.a)
endif()

add_library(modulecore STATIC
    modulecore/ModuleManager.cpp
)
target_include_directories(modulecore PUBLIC ${CMAKE_SOURCE_DIR}/include)
target_link_libraries(modulecore PRIVATE baseutil pubsub)
