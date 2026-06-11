cmake_minimum_required(VERSION 3.25)

project(kairos
    VERSION 0.1.0
    DESCRIPTION "A C++23 bitboard chess engine"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(KAIROS_BUILD_TESTS "Build Kairos test executable" ON)
option(KAIROS_ENABLE_LTO "Enable interprocedural optimization / LTO for release builds" ON)
option(KAIROS_ENABLE_THIN_LTO "Use ThinLTO for Clang release builds" ON)
option(KAIROS_ENABLE_NATIVE_ARCH "Build release binaries for the host CPU" ON)
option(KAIROS_USE_LLD "Use lld for release links when available" ON)
option(KAIROS_DISABLE_EXCEPTIONS "Build without C++ exception handling" OFF)
option(KAIROS_DISABLE_RTTI "Build without C++ RTTI" OFF)
option(KAIROS_ENABLE_ASAN "Enable AddressSanitizer" OFF)
option(KAIROS_ENABLE_UBSAN "Enable UndefinedBehaviorSanitizer" OFF)
option(KAIROS_ENABLE_CLANG_TIDY "Run clang-tidy during compilation" OFF)

configure_file(
    "${PROJECT_SOURCE_DIR}/cmake/kairos_version.h.in"
    "${PROJECT_BINARY_DIR}/generated/kairos_version.h"
    @ONLY
)

list(APPEND CMAKE_MODULE_PATH "${PROJECT_SOURCE_DIR}/cmake")
include(KairosCompilerOptions)

kairos_configure_tooling()
kairos_configure_interprocedural_optimization()
kairos_create_project_options()
kairos_link_compile_commands()

if(KAIROS_BUILD_TESTS)
    enable_testing()
endif()

add_subdirectory(src/engine)
add_subdirectory(src/cli)
add_subdirectory(src/bench)

if(KAIROS_BUILD_TESTS)
    add_subdirectory(src/tests)
endif()
