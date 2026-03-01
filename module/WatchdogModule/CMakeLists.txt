project(WatchdogModule)

set(CMAKE_CXX_STANDARD 14)

include_directories(
    ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/common
)

add_library(WatchdogModule SHARED
    WatchdogModule.cpp
)

target_link_libraries(WatchdogModule
    baseutil
    modulecore
    pthread
)
