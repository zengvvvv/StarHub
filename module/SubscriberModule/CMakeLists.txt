add_library(SubscriberModule SHARED
    SubscriberModule.cpp
)
target_include_directories(SubscriberModule PRIVATE ${CMAKE_SOURCE_DIR}/include ${CMAKE_SOURCE_DIR}/third/sonic-cpp-1.0.2/include)
if(MINGW)
  target_link_options(SubscriberModule PRIVATE -static -static-libstdc++ -static-libgcc)
endif()
target_link_libraries(SubscriberModule PRIVATE baseutil pubsub)
set_target_properties(SubscriberModule PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin/modules
    LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin/modules
)
if(BUILD_THIRD)
  target_link_libraries(SubscriberModule PRIVATE ${CMAKE_BINARY_DIR}/lib/libzmq.a)
endif()
