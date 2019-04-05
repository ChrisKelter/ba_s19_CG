cmake_minimum_required(VERSION 2.8.4)
project(assignment1)

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS}")

add_custom_target(assignment1 COMMAND make -C ${assignment1_SOURCE_DIR}
        CLION_EXE_DIR=${PROJECT_BINARY_DIR})



project(_1)
add_executable(_1 assignment1.c)
include_directories(_1 source)