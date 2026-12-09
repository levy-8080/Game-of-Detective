# DEAD AIR — root build file
#
# One shared C++ library (deadair_core) is compiled by every build:
#   * native builds (g++ / clang++) add the CLI and the CTest suite;
#   * Emscripten builds add the Embind module in wasm/ instead.
cmake_minimum_required(VERSION 3.20)

project(DeadAir
    DESCRIPTION "DEAD AIR - a choice-driven detective thriller"
    LANGUAGES CXX)

# ---------------------------------------------------------------------------
# Language standard: strict C++17 everywhere, no compiler extensions.
# ---------------------------------------------------------------------------
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()

option(DEADAIR_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)
option(DEADAIR_ENABLE_SANITIZERS "Enable AddressSanitizer + UBSan (native GCC/Clang only)" OFF)

# ---------------------------------------------------------------------------
# Shared warning settings. Targets opt in by linking to deadair_warnings.
# These flags are understood identically by GCC, Clang and Emscripten (em++).
# ---------------------------------------------------------------------------
add_library(deadair_warnings INTERFACE)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(deadair_warnings INTERFACE
        -Wall
        -Wextra
        -Wpedantic
        -Wshadow
        -Wnon-virtual-dtor
        -Woverloaded-virtual
        -Wold-style-cast)
    if(DEADAIR_WARNINGS_AS_ERRORS)
        target_compile_options(deadair_warnings INTERFACE -Werror)
    endif()
elseif(MSVC)
    target_compile_options(deadair_warnings INTERFACE /W4 /permissive-)
    if(DEADAIR_WARNINGS_AS_ERRORS)
        target_compile_options(deadair_warnings INTERFACE /WX)
    endif()
endif()

# ---------------------------------------------------------------------------
# Optional sanitizers for native debug builds (catch memory bugs early).
# ---------------------------------------------------------------------------
if(DEADAIR_ENABLE_SANITIZERS AND NOT EMSCRIPTEN AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address,undefined)
endif()

# ---------------------------------------------------------------------------
# Emscripten: every object file must use the same exception model, so the
# flag is applied globally rather than only to the bindings target.
# ---------------------------------------------------------------------------
if(EMSCRIPTEN)
    add_compile_options(-fwasm-exceptions)
    add_link_options(-fwasm-exceptions)
    if(CMAKE_BUILD_TYPE STREQUAL "Release")
        add_compile_options(-O3 -flto)
        add_link_options(-O3 -flto)
    endif()
endif()

# ---------------------------------------------------------------------------
# Targets
# ---------------------------------------------------------------------------
add_subdirectory(engine)

if(EMSCRIPTEN)
    add_subdirectory(wasm)
else()
    add_subdirectory(native)
    enable_testing()
    add_subdirectory(tests)
endif()
