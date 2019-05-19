cmake_minimum_required(VERSION 2.8.4)
project(assignment2)

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS}")

add_custom_target(assignment2 COMMAND make -C ${example2_SOURCE_DIR}
        CLION_EXE_DIR=${PROJECT_BINARY_DIR})


include_directories(assignment2 source)


project(_2)
add_executable(_2 assignment2.c)
include_directories(_2 source)