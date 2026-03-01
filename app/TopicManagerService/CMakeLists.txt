if(BUILD_THIRD)
  add_executable(TopicManagerService
      main.cpp
      PortBitmap.cpp
  )
  target_include_directories(TopicManagerService PRIVATE 
    ${CMAKE_SOURCE_DIR}/include 
    ${CMAKE_SOURCE_DIR}/include/third
    ${CMAKE_SOURCE_DIR}/include/third/zeromq
  )
  target_link_libraries(TopicManagerService PRIVATE pubsub baseutil)
  link_directories(${CMAKE_BINARY_DIR}/lib)
  target_link_libraries(TopicManagerService PRIVATE ${CMAKE_BINARY_DIR}/lib/libzmq.so)
endif()
