add_executable(App
    app/main.cpp
)
target_include_directories(App PRIVATE ${CMAKE_SOURCE_DIR}/include)
target_include_directories(App PRIVATE ${CMAKE_SOURCE_DIR}/third/sonic-cpp-1.0.2/include)
target_compile_options(App PRIVATE -mavx2 -mpclmul -mbmi)
target_link_libraries(App PRIVATE modulecore pubsub baseutil)

if(BUILD_THIRD)
  add_executable(TopicManagerService
      TopicManagerService/main.cpp
  )
  target_include_directories(TopicManagerService PRIVATE 
    ${CMAKE_SOURCE_DIR}/include 
    ${CMAKE_SOURCE_DIR}/third/cppzmq-4.11.0
    ${CMAKE_SOURCE_DIR}/build/third/zeromq/include
    ${CMAKE_SOURCE_DIR}/include/zeromq
  )
  target_link_libraries(TopicManagerService PRIVATE pubsub baseutil)
  link_directories(${CMAKE_SOURCE_DIR}/lib)
  target_link_libraries(App PRIVATE ${CMAKE_SOURCE_DIR}/build/third/zeromq/lib/libzmq.dll.a)
  target_link_libraries(TopicManagerService PRIVATE ${CMAKE_SOURCE_DIR}/build/third/zeromq/lib/libzmq.dll.a)
  add_executable(ZmqTest
      ZmqTest/main.cpp
  )
  target_include_directories(ZmqTest PRIVATE 
    ${CMAKE_SOURCE_DIR}/include 
    ${CMAKE_SOURCE_DIR}/third/cppzmq-4.11.0
    ${CMAKE_SOURCE_DIR}/build/third/zeromq/include
    ${CMAKE_SOURCE_DIR}/include/zeromq
  )
  target_link_libraries(ZmqTest PRIVATE baseutil ${CMAKE_SOURCE_DIR}/build/third/zeromq/lib/libzmq.dll.a)
endif()
