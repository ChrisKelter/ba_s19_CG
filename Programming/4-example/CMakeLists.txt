cmake_minimum_required(VERSION 2.8.4)
project(example4)

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS}")

add_custom_target(examlple4 COMMAND make -C ${example4_SOURCE_DIR}
        CLION_EXE_DIR=${PROJECT_BINARY_DIR})


include_directories(example4 source)


project(_e4)
add_executable(_4 assign_4.c)
include_directories(_4 source)