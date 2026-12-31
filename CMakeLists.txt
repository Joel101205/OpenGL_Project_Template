cmake_minimum_required(VERSION 3.20)
project(hello_window VERSION 1.0.0 LANGUAGES C CXX)

find_package(OpenGL REQUIRED)

add_executable(hello_window
    src/main.cpp
    src/obj_reader.cpp
    src/glad.c
    src/config.cpp
    src/material.cpp
)
target_compile_features(hello_window PRIVATE cxx_std_17)
target_include_directories(hello_window PRIVATE dependencies)
target_compile_definitions(hello_window PRIVATE PROJECT_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(hello_window glfw OpenGL::GL)
