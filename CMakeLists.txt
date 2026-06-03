cmake_minimum_required(VERSION 3.20)
project(resinless LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_executable(resinless src/main.cpp
                         src/artifact.cpp
                         src/rng.cpp)

if (CMAKE_BUILD_TYPE STREQUAL "Debug")
    target_compile_definitions(resinless PRIVATE SZ_DEBUG)
endif()

target_include_directories(resinless PRIVATE include)

target_compile_options(resinless PRIVATE -Wall -Wextra -Wpedantic )
