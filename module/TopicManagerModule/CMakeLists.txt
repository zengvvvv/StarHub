add_library(TopicManagerModule SHARED
    TopicManagerModule.cpp
)
target_include_directories(TopicManagerModule PRIVATE ${CMAKE_SOURCE_DIR}/include ${CMAKE_SOURCE_DIR}/third/sonic-cpp-1.0.2/include ${CMAKE_SOURCE_DIR}/third/shine_serial)
target_compile_options(TopicManagerModule PRIVATE -mavx2 -mpclmul -mbmi)
if(MINGW)
  target_link_options(TopicManagerModule PRIVATE -static -static-libstdc++ -static-libgcc)
endif()
target_link_libraries(TopicManagerModule PRIVATE baseutil pubsub)
set_target_properties(TopicManagerModule PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin/modules
    LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin/modules
)
if(BUILD_THIRD)
  target_compile_definitions(TopicManagerModule PRIVATE PUBSUB_WITH_ZMQ)
  target_include_directories(TopicManagerModule PRIVATE
    ${CMAKE_SOURCE_DIR}/third/cppzmq-4.11.0
    ${CMAKE_BINARY_DIR}/third/cppzmq/include
    ${CMAKE_BINARY_DIR}/third/zeromq/include
    ${CMAKE_SOURCE_DIR}/include/zeromq
  )
  target_link_libraries(TopicManagerModule PRIVATE ${CMAKE_BINARY_DIR}/lib/libzmq.a)
endif()
