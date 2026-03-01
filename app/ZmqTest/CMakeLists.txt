if(BUILD_THIRD)
  add_executable(ZmqTest
      main.cpp
  )
  target_include_directories(ZmqTest PRIVATE 
    ${CMAKE_SOURCE_DIR}/include 
    ${CMAKE_SOURCE_DIR}/third/cppzmq-4.11.0
    ${CMAKE_BINARY_DIR}/third/zeromq/include
    ${CMAKE_SOURCE_DIR}/include/zeromq
  )
  target_link_libraries(ZmqTest PRIVATE baseutil ${CMAKE_BINARY_DIR}/lib/libzmq.a)
endif()
