cmake_minimum_required(VERSION 3.16)
project(lab7_mpi C)

set(CMAKE_C_STANDARD 11)

find_package(MPI REQUIRED COMPONENTS C)

add_executable(lab7 main.c)
target_link_libraries(lab7 PRIVATE MPI::MPI_C)
