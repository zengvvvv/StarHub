cmake_minimum_required(VERSION 3.16)
project(Modules)

add_library(TopicManagerModule SHARED
    TopicManagerModule/TopicManagerModule.cpp
)
target_include_directories(TopicManagerModule PRIVATE ${CMAKE_SOURCE_DIR}/include ${CMAKE_SOURCE_DIR}/third/sonic-cpp-1.0.2/include)
target_compile_options(TopicManagerModule PRIVATE -mavx2 -mpclmul -mbmi)
if(MINGW)
  target_link_options(TopicManagerModule PRIVATE -static -static-libstdc++ -static-libgcc)
endif()
target_link_libraries(TopicManagerModule PRIVATE baseutil pubsub)
set_target_properties(TopicManagerModule PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/build/bin/modules
    LIBRARY_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/build/bin/modules
)
if(BUILD_THIRD)
  target_link_libraries(TopicManagerModule PRIVATE ${CMAKE_SOURCE_DIR}/build/third/zeromq/lib/libzmq.dll.a)
endif()

add_library(ThreadPublisherModule SHARED
    ThreadPublisherModule/ThreadPublisherModule.cpp
)
target_include_directories(ThreadPublisherModule PRIVATE ${CMAKE_SOURCE_DIR}/include ${CMAKE_SOURCE_DIR}/third/sonic-cpp-1.0.2/include)
if(MINGW)
  target_link_options(ThreadPublisherModule PRIVATE -static -static-libstdc++ -static-libgcc)
endif()
target_link_libraries(ThreadPublisherModule PRIVATE baseutil pubsub)
set_target_properties(ThreadPublisherModule PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/build/bin/modules
    LIBRARY_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/build/bin/modules
)
if(BUILD_THIRD)
  target_link_libraries(ThreadPublisherModule PRIVATE ${CMAKE_SOURCE_DIR}/build/third/zeromq/lib/libzmq.dll.a)
endif()

add_library(StatusMonitorModule SHARED
    StatusMonitorModule/StatusMonitorModule.cpp
)
target_include_directories(StatusMonitorModule PRIVATE ${CMAKE_SOURCE_DIR}/include ${CMAKE_SOURCE_DIR}/third/sonic-cpp-1.0.2/include)
if(MINGW)
  target_link_options(StatusMonitorModule PRIVATE -static -static-libstdc++ -static-libgcc)
endif()
target_link_libraries(StatusMonitorModule PRIVATE baseutil pubsub)
set_target_properties(StatusMonitorModule PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/build/bin/modules
    LIBRARY_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/build/bin/modules
)
if(BUILD_THIRD)
  target_link_libraries(StatusMonitorModule PRIVATE ${CMAKE_SOURCE_DIR}/build/third/zeromq/lib/libzmq.dll.a)
endif()

add_library(SubscriberModule SHARED
    SubscriberModule/SubscriberModule.cpp
)
target_include_directories(SubscriberModule PRIVATE ${CMAKE_SOURCE_DIR}/include ${CMAKE_SOURCE_DIR}/third/sonic-cpp-1.0.2/include)
if(MINGW)
  target_link_options(SubscriberModule PRIVATE -static -static-libstdc++ -static-libgcc)
endif()
target_link_libraries(SubscriberModule PRIVATE baseutil pubsub)
set_target_properties(SubscriberModule PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/build/bin/modules
    LIBRARY_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/build/bin/modules
)
if(BUILD_THIRD)
  target_link_libraries(SubscriberModule PRIVATE ${CMAKE_SOURCE_DIR}/build/third/zeromq/lib/libzmq.dll.a)
endif()
