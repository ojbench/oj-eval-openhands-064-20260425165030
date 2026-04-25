
cmake_minimum_required(VERSION 3.10)
project(problem_064)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(code test_simple.cpp)

# Set compiler flags
target_compile_options(code PRIVATE -Wall -Wextra -O2)
