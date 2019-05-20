cmake_minimum_required(VERSION 2.8.4)
project(assignment3)

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS}")

add_custom_target(assignment3 COMMAND make -C ${example3_SOURCE_DIR}
        CLION_EXE_DIR=${PROJECT_BINARY_DIR})


include_directories(assignment3 source)


project(_3)
add_executable(_3 assignment3.c)
include_directories(_3 source)