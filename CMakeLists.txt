cmake_minimum_required(VERSION 3.20)
project(resinless VERSION 0.1.0 LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_executable(resinless src/main.cpp
                         src/artifact.cpp
                         src/domain.cpp
                         src/artifact_set.cpp
                         src/json_loader.cpp
                         src/rng.cpp)

if (CMAKE_BUILD_TYPE STREQUAL "Debug")
    target_compile_definitions(resinless PRIVATE SZ_DEBUG)
endif()

target_compile_definitions(resinless PRIVATE RESINLESS_VERSION="${PROJECT_VERSION}")

target_include_directories(resinless PRIVATE include include/third_party)

target_compile_options(resinless PRIVATE -Wall -Wextra -Wpedantic)

install(TARGETS resinless DESTINATION $ENV{HOME}/.local/bin)
install(DIRECTORY resources/ DESTINATION $ENV{HOME}/.local/share/resinless)
