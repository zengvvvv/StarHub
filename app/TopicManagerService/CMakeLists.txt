if(BUILD_THIRD)
  add_executable(TopicManagerService
      main.cpp
      PortBitmap.cpp
  )
  target_include_directories(TopicManagerService PRIVATE 
    ${CMAKE_SOURCE_DIR}/include 
    ${CMAKE_SOURCE_DIR}/third/cppzmq-4.11.0
    ${CMAKE_BINARY_DIR}/third/zeromq/include
    ${CMAKE_SOURCE_DIR}/include/zeromq
  )
  target_link_libraries(TopicManagerService PRIVATE pubsub baseutil)
  link_directories(${CMAKE_BINARY_DIR}/lib)
  target_link_libraries(TopicManagerService PRIVATE ${CMAKE_BINARY_DIR}/lib/libzmq.a)
endif()
