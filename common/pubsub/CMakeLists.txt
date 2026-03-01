add_library(pubsub SHARED
    PubSub.cpp
    TopicManagerClient.cpp
)
target_include_directories(pubsub PUBLIC ${CMAKE_SOURCE_DIR}/include ${CMAKE_SOURCE_DIR}/third/shine_serial)
target_link_libraries(pubsub PRIVATE baseutil)
target_include_directories(pubsub PRIVATE ${CMAKE_SOURCE_DIR}/third/sonic-cpp-1.0.2/include)
target_compile_options(pubsub PRIVATE -mavx2 -mpclmul -mbmi)

option(ENABLE_PUBSUB_ZMQ "Enable ZeroMQ in PubSub" ON)
if(ENABLE_PUBSUB_ZMQ)
  target_compile_definitions(pubsub PRIVATE PUBSUB_WITH_ZMQ)
  target_include_directories(pubsub PRIVATE
    ${CMAKE_SOURCE_DIR}/third/cppzmq-4.11.0
    ${CMAKE_BINARY_DIR}/third/cppzmq/include
    ${CMAKE_BINARY_DIR}/third/zeromq/include
    ${CMAKE_SOURCE_DIR}/include/zeromq
  )
  target_link_libraries(pubsub PUBLIC ${CMAKE_BINARY_DIR}/lib/libzmq.a)
endif()
