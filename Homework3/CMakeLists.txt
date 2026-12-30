cmake_minimum_required(VERSION 3.16)
project(Homework3Sorting LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(sort_bench
    src/main.cpp
    src/sort_algorithms.cpp
)
target_compile_options(sort_bench PRIVATE -O2 -Wall -Wextra)
set_target_properties(sort_bench PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/bin"
)
