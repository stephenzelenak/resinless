cmake_minimum_required(VERSION 3.20)

project(resinless VERSION 0.1.0 LANGUAGES CXX)

enable_testing()

include(GNUInstallDirs)

add_library(resinless_core STATIC
    src/artifact.cpp
    src/artifact_set.cpp
    src/build.cpp
    src/character.cpp
    src/domain.cpp
    src/json_loader.cpp
    src/rng.cpp
    src/score.cpp
    src/utils.cpp
)

add_executable(resinless
    src/main.cpp
)

add_executable(resinless_tests
    tests/score_test.cpp
)

target_link_libraries(resinless PRIVATE
    resinless_core
)

target_link_libraries(resinless_tests PRIVATE
    resinless_core
)

set_target_properties(resinless resinless_core resinless_tests PROPERTIES
    CXX_STANDARD 23
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)

target_compile_definitions(resinless PRIVATE
    RESINLESS_VERSION="${PROJECT_VERSION}"
)

target_compile_definitions(resinless_core PUBLIC
    $<$<CONFIG:Debug>:SZ_DEBUG>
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
target_compile_options(resinless_tests PRIVATE ${RESINLESS_WARNINGS})

add_test(NAME score_tests COMMAND resinless_tests)

install(TARGETS resinless
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

install(DIRECTORY resources/
    DESTINATION ${CMAKE_INSTALL_DATADIR}/resinless
)
