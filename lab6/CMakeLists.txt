# Лабораторная работа 6. Вариант 5 (Qt Widgets + dlib, фоновый поток).
#
# Сборка CMake:
#   cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
#   cmake --build build -j
#
# Как подключается dlib (для отчёта):
#  1) Системный пакет (рекомендуемый способ в Linux):
#       sudo apt install libdlib-dev            # Debian/Ubuntu
#     тогда find_package(dlib REQUIRED) находит dlibConfig.cmake
#     в /usr/lib/x86_64-linux-gnu/cmake/dlib и цель dlib::dlib
#     (заголовок <dlib/...> лежит в /usr/include/dlib, библиотека -ldlib).
#  2) Из исходников (если пакета нет):
#       git clone --recursive https://github.com/dlab/dlib   # dlib.net/dlib.git
#       add_subdirectory(/path/to/dlib ${CMAKE_BINARY_DIR}/dlib_build)
#     (этот путь включён ниже как резервный вариант через DLIB_SOURCE_DIR).
#  3) Ручные пути: -DDLIB_INCLUDE_DIR=/path/to/dlib -DDLIB_LIBRARY=/path/to/libdlib.a
cmake_minimum_required(VERSION 3.16)
project(lab6_facedetect LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)          # авогенерация moc для Q_OBJECT классов

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets Concurrent)

# --------------------------- dlib -------------------------------------
option(USE_DLIB "Build with real dlib face detector" ON)
set(DLIB_FOUND_FLAG OFF)

if(USE_DLIB)
    # 1) системный / установленный dlib
    find_package(dlib CONFIG QUIET)
    if(dlib_FOUND AND TARGET dlib::dlib)
        set(DLIB_FOUND_FLAG ON)
        message(STATUS "dlib: найден через find_package(dlib) -> dlib::dlib")
    endif()

    # 2) dlib из исходников через add_subdirectory
    if(NOT DLIB_FOUND_FLAG AND DEFINED DLIB_SOURCE_DIR AND EXISTS "${DLIB_SOURCE_DIR}/CMakeLists.txt")
        add_subdirectory(${DLIB_SOURCE_DIR} ${CMAKE_BINARY_DIR}/dlib_build)
        if(TARGET dlib::dlib)
            set(DLIB_FOUND_FLAG ON)
            message(STATUS "dlib: подключён из исходников (${DLIB_SOURCE_DIR})")
        endif()
    endif()

    # 3) ручные пути к заголовкам и библиотеке
    if(NOT DLIB_FOUND_FLAG AND DEFINED DLIB_INCLUDE_DIR AND DEFINED DLIB_LIBRARY)
        add_library(dlib_manual STATIC IMPORTED)
        set_target_properties(dlib_manual PROPERTIES
            IMPORTED_LOCATION "${DLIB_LIBRARY}"
            INTERFACE_INCLUDE_DIRECTORIES "${DLIB_INCLUDE_DIR}")
        add_library(dlib::dlib ALIAS dlib_manual)
        set(DLIB_FOUND_FLAG ON)
        message(STATUS "dlib: подключён вручную (${DLIB_INCLUDE_DIR}, ${DLIB_LIBRARY})")
    endif()

    if(NOT DLIB_FOUND_FLAG)
        message(WARNING
            "dlib не найден. Приложение соберётся с заглушкой детекции (без HAS_DLIB).\n"
            "Установите dlib: 'sudo apt install libdlib-dev' или передайте\n"
            "-DDLIB_SOURCE_DIR=/path/to/dlib либо -DDLIB_INCLUDE_DIR=... -DDLIB_LIBRARY=...")
    endif()
endif()

qt_add_executable(lab6
    main.cpp
    facedetectorthread.h
    facedetectorthread.cpp
)

target_link_libraries(lab6 PRIVATE
    Qt6::Core Qt6::Gui Qt6::Widgets Qt6::Concurrent)

if(DLIB_FOUND_FLAG)
    target_link_libraries(lab6 PRIVATE dlib::dlib)
    target_compile_definitions(lab6 PRIVATE HAS_DLIB)
endif()
