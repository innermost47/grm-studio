# SPDX-License-Identifier: AGPL-3.0-or-later
# Copyright (C) 2026 Anthony Charretier
#
# The reference the studio's hand pan is checked against: GRM Hand Pan v0.2.3, its core only (headers without JUCE),
# built with the studio's own cppgrm so that the two compute with the same engine. Its CMake project is not run: its
# sources are fetched and its calibration tool is built and run here, as its own build does.
#
#   target grmh_reference: #include "grm_hand_pan/core/<header>.hpp" (namespace grmh), calibration solved
include(FetchContent)

set(GRMS_REFERENCE_DIR ${CMAKE_BINARY_DIR}/reference)
FetchContent_Declare(grm_hand_pan
    GIT_REPOSITORY https://github.com/innermost47/grm-hand-pan.git
    GIT_TAG        v0.2.3
    GIT_SHALLOW    ON
    SOURCE_DIR     ${GRMS_REFERENCE_DIR}/grm_hand_pan
    # a directory without CMakeLists.txt: the sources are fetched, the project is not added
    SOURCE_SUBDIR  no-cmake-project)
FetchContent_MakeAvailable(grm_hand_pan)

# SYSTEM: the reference is checked against, not held to the studio's warnings
add_library(grmh_reference INTERFACE)
target_include_directories(grmh_reference SYSTEM INTERFACE ${GRMS_REFERENCE_DIR})
target_link_libraries(grmh_reference INTERFACE cppgrm)

grms_add_build_solver(grmh_solve_calibration
    SOURCE   ${grm_hand_pan_SOURCE_DIR}/tools/solve_calibration.cpp
    HEADER   solved_calibration.hpp
    CONSUMER grmh_reference
    LINK     cppgrm)
