# SPDX-License-Identifier: AGPL-3.0-or-later
# Copyright (C) 2026 Anthony Charretier
#
# What depends only on compiled-in data is solved when the studio is built, never when it starts:
#
#   grms_add_build_solver(<tool> SOURCE <tool.cpp> HEADER <file.hpp> CONSUMER <target> [LINK <targets>...])
#
# builds <tool> (a kit/header_tool.hpp main), runs it to write build/generated/<file.hpp>, and makes <target> wait for
# it and see build/generated. The tool links the kit with the studio's warnings, or only LINK when given (a tool that
# is not the studio's own code, such as a reference instrument's). It runs again whenever it is rebuilt, that is
# whenever a header it includes (data or networks) changes; it rewrites the header only when its text changes, so an
# unchanged result recompiles nothing.
set(GRMS_GENERATED_DIR ${CMAKE_BINARY_DIR}/generated)

function(grms_add_build_solver tool)
    cmake_parse_arguments(PARSE_ARGV 1 ARG "" "SOURCE;HEADER;CONSUMER" "LINK")
    if(NOT ARG_SOURCE OR NOT ARG_HEADER OR NOT ARG_CONSUMER)
        message(FATAL_ERROR "grms_add_build_solver(${tool}): SOURCE, HEADER and CONSUMER are required")
    endif()

    if(NOT ARG_LINK)
        set(ARG_LINK grms_kit grms_warnings)
    endif()
    add_executable(${tool} ${ARG_SOURCE})
    target_link_libraries(${tool} PRIVATE ${ARG_LINK})

    set(header ${GRMS_GENERATED_DIR}/${ARG_HEADER})
    set(stamp ${CMAKE_CURRENT_BINARY_DIR}/${tool}.stamp)
    add_custom_command(OUTPUT ${stamp}
        BYPRODUCTS ${header}
        COMMAND ${CMAKE_COMMAND} -E make_directory ${GRMS_GENERATED_DIR}
        COMMAND ${tool} ${header}
        COMMAND ${CMAKE_COMMAND} -E touch ${stamp}
        DEPENDS ${tool}
        COMMENT "Solving ${ARG_HEADER}"
        VERBATIM)
    add_custom_target(${tool}_header DEPENDS ${stamp})

    get_target_property(consumer_type ${ARG_CONSUMER} TYPE)
    if(consumer_type STREQUAL "INTERFACE_LIBRARY")
        target_include_directories(${ARG_CONSUMER} INTERFACE ${GRMS_GENERATED_DIR})
    else()
        target_include_directories(${ARG_CONSUMER} PRIVATE ${GRMS_GENERATED_DIR})
    endif()
    add_dependencies(${ARG_CONSUMER} ${tool}_header)
endfunction()
