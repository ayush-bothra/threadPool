cmake_minimum_required(VERSION 3.20)

project(ThreadPool LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(test_dynamic_array
    tests/test_dynamic_array.cpp
)

target_include_directories(test_dynamic_array PRIVATE include)
