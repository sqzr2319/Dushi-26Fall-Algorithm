cmake_minimum_required(VERSION 3.16)
project(Homework2 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

set(CMAKE_CXX_FLAGS_RELEASE "-O2")
set(CMAKE_CXX_FLAGS_DEBUG "-O0 -g")

if(MSVC)
  add_compile_options(/W3 /EHsc)
else()
  add_compile_options(-Wall -Wextra -Wno-unused-parameter)
endif()

set(HW2_BIN_DIR "${CMAKE_SOURCE_DIR}/bin")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${HW2_BIN_DIR}")
foreach(cfg IN ITEMS DEBUG RELEASE RELWITHDEBINFO MINSIZEREL)
  set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_${cfg} "${HW2_BIN_DIR}")
endforeach()

# 题 1：朴素矩阵乘法、普通分治矩阵乘法、Strassen 矩阵乘法。
add_executable(matrix_bench
  src/matrix/main_bench.cpp
  src/matrix/matrix.cpp
)
target_include_directories(matrix_bench PRIVATE src)

# 题 2：暴力最近点对与 Θ(n lg n) 分治最近点对。
add_executable(closestpair
  src/closestpair/main_closestpair.cpp
  src/closestpair/closestpair.cpp
)
target_include_directories(closestpair PRIVATE src)

message(STATUS "Homework2: 仅构建课件要求的串行算法")
message(STATUS "Homework2: 可执行文件输出到 ${HW2_BIN_DIR}")
