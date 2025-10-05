cmake_minimum_required(VERSION 3.18)

project(tiny_ecs LANGUAGES CXX VERSION 2025.0.0)

add_library(tiny_ecs INTERFACE
        include/tiny_ecs/population
        include/tiny_ecs/registry
        include/tiny_ecs/sparse_vector
        include/tiny_ecs/tuple
        include/tiny_ecs/vector
)

target_include_directories(tiny_ecs INTERFACE include)

target_compile_features(tiny_ecs INTERFACE cxx_std_23)
