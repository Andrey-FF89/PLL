cmake_minimum_required(VERSION 3.16)
project(lab4_photoframe LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Gui Core)

qt_standard_project_setup()

qt_add_executable(lab4
    main.cpp
    photoframe.h
)

target_link_libraries(lab4 PRIVATE Qt6::Widgets Qt6::Gui Qt6::Core)
