add_library(modulecore SHARED
    ModuleManager.cpp
)
target_include_directories(modulecore PUBLIC 
    ${CMAKE_SOURCE_DIR}/include 
    ${CMAKE_SOURCE_DIR}/include/third
)
target_link_libraries(modulecore PRIVATE baseutil ${CMAKE_DL_LIBS})
