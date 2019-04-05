cmake_minimum_required(VERSION 2.8.4)
project(CG-PS)

add_subdirectory(Programming/1-exercise)
add_subdirectory(Programming/2-example)
add_subdirectory(Programming/2-exercise)

# for intellij code insights
project(_1)
add_executable(_1 Programming/1-exercise/assignment1.c)
include_directories(_1 Programming/1-exercise/source)

project(_2example)
add_executable(_2example Programming/2-example/example2.c)
include_directories(_2example Programming/2-example/source)

project(_2)
add_executable(_2 Programming/2-exercise/assignment2.c)
include_directories(_2 Programming/2-exercise/source)