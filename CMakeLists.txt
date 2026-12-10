cmake_minimum_required(VERSION 3.20)

project(SmartFinder VERSION 0.1.0 LANGUAGES C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

add_executable(smartfinder src/main.c)

target_compile_options(smartfinder PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)