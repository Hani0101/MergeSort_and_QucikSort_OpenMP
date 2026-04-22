cmake_minimum_required(VERSION 3.10)
project(coding C)

set(CMAKE_C_STANDARD 11)

set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -fopenmp")

#add_executable(project parallel_merge_sort_study.c)
add_executable(project parallel_quick_sort_study.c)

target_link_libraries(project gomp)
