cmake_minimum_required(VERSION 2.8.4)
project(example2)

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS}")

add_custom_target(example2 COMMAND make -C ${example2_SOURCE_DIR}
        CLION_EXE_DIR=${PROJECT_BINARY_DIR})

include_directories(.)

project(_2example)
add_executable(_2example example2.c)
include_directories(_2example source)