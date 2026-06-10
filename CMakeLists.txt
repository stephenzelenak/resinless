cmake_minimum_required(VERSION 3.20)

project(resinless VERSION 0.1.0 LANGUAGES CXX)

include(GNUInstallDirs)

add_executable(resinless
    src/main.cpp
    src/artifact.cpp
    src/build.cpp
    src/character.cpp
    src/domain.cpp
    src/json_loader.cpp
    src/rng.cpp
    src/utils.cpp
)

set_target_properties(resinless PROPERTIES
    CXX_STANDARD 23
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)

target_compile_definitions(resinless PRIVATE
    RESINLESS_VERSION="${PROJECT_VERSION}"
    $<$<CONFIG:Debug>:SZ_DEBUG>
)

target_include_directories(resinless PRIVATE
    include
    include/third_party
)

if(MSVC)
    target_compile_options(resinless PRIVATE
        /W4
        /permissive-
        /Zc:__cplusplus
        /EHsc
    )
else()
    target_compile_options(resinless PRIVATE
        -Wall
        -Wextra
        -Wpedantic
    )
endif()

install(TARGETS resinless
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

install(DIRECTORY resources/
    DESTINATION ${CMAKE_INSTALL_DATADIR}/resinless
)
