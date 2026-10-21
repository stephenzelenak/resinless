cmake_minimum_required(VERSION 3.20)

project(resinless VERSION 0.1.0 LANGUAGES CXX)

include(CTest)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(CheckCXXSourceCompiles)

check_cxx_source_compiles([[
    #include <expected>
    #include <cstdint>
    #include <print>
    #include <string>

    int main()
    {
        std::expected<uint8_t, std::string> value = 255;
        std::println("{}", value.value());
        return 0;
    }
]] RESINLESS_HAS_REQUIRED_CXX23)

if(NOT RESINLESS_HAS_REQUIRED_CXX23)
    # CMake resolves and caches the compiler at project() time, so we cannot
    # switch to a working one here — the most we can do is name one.
    if(UNIX)
        find_program(RESINLESS_NEWER_GXX NAMES g++-15 g++-14)
    endif()

    if(RESINLESS_NEWER_GXX)
        set(RESINLESS_FIX_HINT
"A suitable compiler is already installed:
  ${RESINLESS_NEWER_GXX}

The compiler is cached, so remove the build directory before reconfiguring:
  rm -rf ${CMAKE_BINARY_DIR}
  cmake --preset <name> -DCMAKE_CXX_COMPILER=${RESINLESS_NEWER_GXX}
")
    elseif(UNIX)
        set(RESINLESS_FIX_HINT
"No suitable compiler found. On Debian/Ubuntu:
  sudo apt install g++-14
  rm -rf ${CMAKE_BINARY_DIR}
  cmake --preset <name> -DCMAKE_CXX_COMPILER=g++-14
")
    else()
        set(RESINLESS_FIX_HINT
"On Windows, update Visual Studio 2022 to a recent 17.x — <print> needs a
newer MSVC STL than <expected> does, so a toolset new enough for one may
still be too old for the other.
")
    endif()

    message(FATAL_ERROR
        "resinless requires C++23 library support including "
        "std::expected and std::print.\n"
        "  Compiler: ${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION}\n"
        "  Path:     ${CMAKE_CXX_COMPILER}\n"
        "\n"
        "The constraint is the standard library, not the compiler alone: "
        "<print> arrived in libstdc++ 14, and clang uses libstdc++ by default "
        "on Linux. Need GCC >= 14, or clang against libstdc++ >= 14.\n"
        "\n"
        "${RESINLESS_FIX_HINT}"
    )
endif()

include(GNUInstallDirs)

add_library(resinless_core STATIC
    src/args.cpp
    src/artifact.cpp
    src/artifact_set.cpp
    src/build.cpp
    src/character.cpp
    src/domain.cpp
    src/json_loader.cpp
    src/score.cpp
    src/utils.cpp
    src/weapon.cpp
)

add_executable(resinless
    src/main.cpp
)

target_link_libraries(resinless PRIVATE
    resinless_core
)

check_cxx_source_compiles("
#include <version>
#ifndef __GLIBCXX__
#error not libstdc++
#endif
int main() {}
" RESINLESS_USES_LIBSTDCXX)

if(RESINLESS_USES_LIBSTDCXX)
    target_link_libraries(resinless_core PUBLIC stdc++exp)
endif()

target_compile_definitions(resinless PRIVATE
    RESINLESS_VERSION="${PROJECT_VERSION}"
)

target_compile_definitions(resinless_core PUBLIC
    $<$<CONFIG:Debug>:SZ_DEBUG>
    RESINLESS_SOURCE_DATA_DIR="${CMAKE_SOURCE_DIR}/resources"
)

target_include_directories(resinless_core PUBLIC
    include
)

if(MSVC)
    set(RESINLESS_WARNINGS /W4 /permissive- /Zc:__cplusplus /EHsc)
else()
    set(RESINLESS_WARNINGS -Wall -Wextra -Wpedantic)
endif()

target_compile_options(resinless_core PRIVATE ${RESINLESS_WARNINGS})
target_compile_options(resinless PRIVATE ${RESINLESS_WARNINGS})

function(add_test_executable target)
    add_executable(${target} tests/${target}.cpp)
    target_link_libraries(${target} PRIVATE resinless_core)
    target_compile_options(${target} PRIVATE ${RESINLESS_WARNINGS})
    add_test(NAME ${target} COMMAND ${target})
endfunction()

if(BUILD_TESTING)
    add_test_executable(score_test)
    add_test_executable(substat_distribution_test)
    add_test_executable(build_data_test)
    add_test_executable(find_builds_test)
    add_test_executable(plan_progress_test)
endif()

install(TARGETS resinless
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

if(WIN32)
    install(DIRECTORY resources/
    DESTINATION $ENV{LOCALAPPDATA}/resinless
    )
else()
    install(DIRECTORY resources/
    DESTINATION ${CMAKE_INSTALL_DATADIR}/resinless
    )
endif()
