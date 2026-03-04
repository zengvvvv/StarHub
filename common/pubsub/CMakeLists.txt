add_library(pubsub SHARED
    PubSub.cpp
    TopicManagerClient.cpp
)
target_include_directories(pubsub PUBLIC 
    ${CMAKE_SOURCE_DIR}/include 
    ${CMAKE_SOURCE_DIR}/include/third
    ${CMAKE_SOURCE_DIR}/include/third/shine_serial
)
target_link_libraries(pubsub PRIVATE baseutil)
target_compile_options(pubsub PRIVATE -mavx2 -mpclmul -mbmi)

option(ENABLE_PUBSUB_ZMQ "Enable ZeroMQ in PubSub" ON)
if(ENABLE_PUBSUB_ZMQ)
  target_compile_definitions(pubsub PRIVATE PUBSUB_WITH_ZMQ)
  target_include_directories(pubsub PRIVATE
    ${CMAKE_SOURCE_DIR}/include/third/zeromq
  )
  target_link_libraries(pubsub PUBLIC libzmq-static)
endif()
