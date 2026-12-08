# SPDX-License-Identifier: AGPL-3.0-or-later
# Copyright (C) 2026 Anthony Charretier
#
# Tests without JUCE: tests/<source>.cpp built against the kit, registered in ctest as <ctest_name>.
enable_testing()

function(grms_add_test source ctest_name)
    add_executable(${source} ${source}.cpp)
    target_link_libraries(${source} PRIVATE grms_kit grms_warnings)
    target_include_directories(${source} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    add_test(NAME ${ctest_name} COMMAND ${source})
    # a test that hangs (a thread waiting forever) fails instead of blocking the run
    set_tests_properties(${ctest_name} PROPERTIES TIMEOUT 120)
endfunction()
