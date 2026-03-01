add_library(StatusMonitorModule SHARED
    StatusMonitorModule.cpp
)
target_include_directories(StatusMonitorModule PRIVATE ${CMAKE_SOURCE_DIR}/include ${CMAKE_SOURCE_DIR}/third/sonic-cpp-1.0.2/include ${CMAKE_SOURCE_DIR}/third/shine_serial)
if(MINGW)
  target_link_options(StatusMonitorModule PRIVATE -static -static-libstdc++ -static-libgcc)
endif()
target_link_libraries(StatusMonitorModule PRIVATE baseutil pubsub)
set_target_properties(StatusMonitorModule PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin/modules
    LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin/modules
)
if(BUILD_THIRD)
  target_link_libraries(StatusMonitorModule PRIVATE ${CMAKE_BINARY_DIR}/lib/libzmq.a)
endif()
