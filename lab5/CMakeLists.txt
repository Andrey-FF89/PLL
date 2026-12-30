# Лабораторная работа 5. OpenMP (C++17).
# Сборка:
#   cmake -S . -B build && cmake --build build -j
cmake_minimum_required(VERSION 3.16)
project(lab5_openmp LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

find_package(OpenMP REQUIRED)

add_executable(lab5 main.cpp)
target_link_libraries(lab5 PRIVATE OpenMP::OpenMP_CXX)
