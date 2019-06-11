cmake_minimum_required(VERSION 2.8.4)
project(assignment5)

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS}")

add_custom_target(assignment5 COMMAND make -C ${assignment5_SOURCE_DIR}
        CLION_EXE_DIR=${PROJECT_BINARY_DIR})


include_directories(assignment5 source)


project(_e5)
add_executable(_5e assignment5.c)
include_directories(_5e source)