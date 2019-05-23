cmake_minimum_required(VERSION 2.8.4)
project(example3)

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS}")

add_custom_target(example3 COMMAND make -C ${example3_SOURCE_DIR}
        CLION_EXE_DIR=${PROJECT_BINARY_DIR})


include_directories(example3 source)


project(_3exa)
add_executable(_3exa assign_3.c)
include_directories(_3exa source)