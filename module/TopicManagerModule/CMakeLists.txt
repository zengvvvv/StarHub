add_library(TopicManagerModule SHARED
    TopicManagerModule.cpp
)
target_include_directories(TopicManagerModule PRIVATE 
    ${CMAKE_SOURCE_DIR}/include 
    ${CMAKE_SOURCE_DIR}/include/third
)
target_compile_options(TopicManagerModule PRIVATE -mavx2 -mpclmul -mbmi)
if(MINGW)
  target_link_options(TopicManagerModule PRIVATE -static -static-libstdc++ -static-libgcc)
endif()
target_link_libraries(TopicManagerModule PRIVATE baseutil pubsub modulecore)
set_target_properties(TopicManagerModule PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin/modules
    LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin/modules
)

# Enable ZMQ unconditionally for now as requested
target_compile_definitions(TopicManagerModule PRIVATE PUBSUB_WITH_ZMQ)
target_include_directories(TopicManagerModule PRIVATE
    ${CMAKE_SOURCE_DIR}/include/third/zeromq
)
target_link_libraries(TopicManagerModule PRIVATE ${CMAKE_BINARY_DIR}/lib/libzmq.so)
