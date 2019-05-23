cmake_minimum_required(VERSION 2.8.4)
project(assignment4)

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS}")

add_custom_target(assignment4 COMMAND make -C ${assignment4_SOURCE_DIR}
        CLION_EXE_DIR=${PROJECT_BINARY_DIR})


include_directories(assignment4 source)


project(_e4)
add_executable(_4e assignment4.c)
include_directories(_4e source)