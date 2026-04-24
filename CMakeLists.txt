cmake_minimum_required(VERSION 3.16)
project(main LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# ===== Build type & optimization =====
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

# 全局编译选项（GCC/Clang）
add_compile_options(-O3 -W)
set(LIB_ROOT /home/yulin/mock_abc/lib)
set(ABC_ROOT ${LIB_ROOT}/abc)
set(MT_ROOT  ${LIB_ROOT}/mockturtle)

# 让 mockturtle 自己把 kitty 等依赖传递出来
add_subdirectory(${MT_ROOT} ${CMAKE_BINARY_DIR}/mockturtle_build)

add_executable(main
  src/main.cc
  src/convert.cc
  src/mockopt.cc
)

target_include_directories(main PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/include
  ${ABC_ROOT}/src/include
)

target_link_libraries(main PRIVATE
  mockturtle
  ${ABC_ROOT}/libabc.so
  pthread
  m
  dl
)