# SPDX-License-Identifier: AGPL-3.0-or-later
# Copyright (C) 2026 Anthony Charretier
cmake_minimum_required(VERSION 3.25)
project(GRMStudio VERSION 0.1.0 LANGUAGES C CXX)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Choose the build type" FORCE)
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# floating-point expressions computed as written, on every compiler: GCC and Clang fuse a multiply and an add into
# one rounding by default where the processor can (ARM64 always can), which changes the last bit from one machine to
# the next; the studio's results, and its checks against GRM Hand Pan to the bit, must not depend on the machine.
# MSVC never fuses without /fp:contract.
if(NOT MSVC)
    add_compile_options(-ffp-contract=off)
endif()

option(GRMS_BUILD_TESTS "Build the unit and integration tests" OFF)
option(GRMS_BUILD_UI "Build the interface (L6, JUCE)" ON)

list(APPEND CMAKE_MODULE_PATH ${CMAKE_CURRENT_SOURCE_DIR}/cmake)
include(dependencies)
include(warnings)
include(build_solvers)

# L1 to L5 (kit, modules, instruments, scene, session) without JUCE: headers included from the repository root
# ("kit/...", "models/...", "constants/..."), on top of the GRM engine
add_library(grms_kit INTERFACE)
target_include_directories(grms_kit INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(grms_kit INTERFACE cppgrm)

# L3, the instruments: each one the kit and the calibrations its build solves
add_library(grms_handpan INTERFACE)
target_link_libraries(grms_handpan INTERFACE grms_kit)
grms_add_build_solver(solve_handpan_calibration
    SOURCE   tools/solve_handpan_calibration.cpp
    HEADER   solved_handpan_calibration.hpp
    CONSUMER grms_handpan)
find_package(Threads REQUIRED)
add_library(grms_didgeridoo INTERFACE)
target_link_libraries(grms_didgeridoo INTERFACE grms_kit)
grms_add_build_solver(solve_didgeridoo_lips
    SOURCE   tools/solve_didgeridoo_lips.cpp
    HEADER   solved_didgeridoo_lips.hpp
    CONSUMER grms_didgeridoo
    LINK     grms_kit grms_warnings Threads::Threads)

# L4, the scene: the room, the sources, the listener and the heads it hears through
include(sofa)
include(hrtf_sets)
add_library(grms_scene INTERFACE)
target_link_libraries(grms_scene INTERFACE grms_kit grms_mysofa)

# L5, the session: the instruments played in the room, the audio graph, the solvers behind them
add_library(grms_session INTERFACE)
target_link_libraries(grms_session INTERFACE grms_handpan grms_scene Threads::Threads)

# L6, the interface (JUCE): the design system, and later the application
if(GRMS_BUILD_UI)
    include(juce)
endif()

if(GRMS_BUILD_TESTS)
    include(testing)
    add_subdirectory(tests)
endif()
