project(App)

set(CMAKE_CXX_STANDARD 14)

include_directories(
    ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/common
)

add_executable(App main.cpp)

target_link_libraries(App
    baseutil
    modulecore
    pthread
    dl
)
