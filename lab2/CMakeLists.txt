# Лабораторная работа 2. std::thread (C++17).
# Сборка:
#   cmake -S . -B build && cmake --build build -j
cmake_minimum_required(VERSION 3.16)
project(lab2_threads LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

find_package(Threads REQUIRED)

add_executable(lab2 main.cpp)
target_link_libraries(lab2 PRIVATE Threads::Threads)
