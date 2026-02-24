cmake_minimum_required(VERSION 3.16)
project(TraeProject)

# 强制使用C++11标准
set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 设置输出目录
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/lib)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/build/bin)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/build/bin)

# 包含头文件目录
include_directories(${CMAKE_SOURCE_DIR}/include)

# 可选构建第三方库（最小验证可关闭）
option(BUILD_THIRD "Build third-party libraries" OFF)

if(MINGW)
  set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -static -static-libstdc++ -static-libgcc")
endif()
if(BUILD_THIRD)
  link_directories(${CMAKE_SOURCE_DIR}/lib)
endif()

# 添加子目录
if(BUILD_THIRD)
  add_subdirectory(third)
endif()
add_subdirectory(common)
add_subdirectory(module)
add_subdirectory(app)
