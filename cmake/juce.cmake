# SPDX-License-Identifier: AGPL-3.0-or-later
# Copyright (C) 2026 Anthony Charretier
#
# L6, the interface: JUCE (AGPL-3.0 or commercial, the studio takes the AGPL), pinned to the version GRM Guitar and
# GRM Hand Pan build with. Nothing below L6 sees it.
#
#   grms_juce        the JUCE modules, compiled once in a static library, without the studio's strict warnings;
#                    their headers are SYSTEM for whoever links it
#   grms_ui_assets   the typefaces, icons and images embedded in the binary
#   grms_ui          the studio's interface: constants/ui, app/ (strict warnings), on the session (L5)
#   grm_studio       the application
include(FetchContent)

FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.15
    GIT_SHALLOW    ON
    SYSTEM)
FetchContent_MakeAvailable(JUCE)

# the static library of JUCE modules, as JUCE's CMake API describes it: the modules' sources compile here only, and
# their definitions and include directories pass on to whoever links it
add_library(grms_juce STATIC)
target_link_libraries(grms_juce
    PRIVATE juce::juce_gui_basics juce::juce_audio_utils
    PUBLIC  juce::juce_recommended_config_flags)
target_compile_definitions(grms_juce
    PUBLIC    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_MODAL_LOOPS_PERMITTED=0
    INTERFACE $<TARGET_PROPERTY:grms_juce,COMPILE_DEFINITIONS>)
target_include_directories(grms_juce SYSTEM INTERFACE $<TARGET_PROPERTY:grms_juce,INCLUDE_DIRECTORIES>)

juce_add_binary_data(grms_ui_assets
    HEADER_NAME ui_assets.h
    NAMESPACE   grms_assets
    SOURCES
        ${PROJECT_SOURCE_DIR}/assets/fonts/noto-sans-regular.ttf
        ${PROJECT_SOURCE_DIR}/assets/fonts/noto-sans-bold.ttf
        ${PROJECT_SOURCE_DIR}/assets/fonts/noto-sans-italic.ttf
        ${PROJECT_SOURCE_DIR}/assets/fonts/michroma-regular.ttf
        ${PROJECT_SOURCE_DIR}/assets/icons/caret-down.svg
        ${PROJECT_SOURCE_DIR}/assets/icons/caret-left.svg
        ${PROJECT_SOURCE_DIR}/assets/icons/caret-right.svg
        ${PROJECT_SOURCE_DIR}/assets/icons/copy.svg
        ${PROJECT_SOURCE_DIR}/assets/icons/dots-three.svg
        ${PROJECT_SOURCE_DIR}/assets/icons/floppy-disk.svg
        ${PROJECT_SOURCE_DIR}/assets/icons/folder-open.svg
        ${PROJECT_SOURCE_DIR}/assets/icons/gear.svg
        ${PROJECT_SOURCE_DIR}/assets/icons/metronome.svg
        ${PROJECT_SOURCE_DIR}/assets/icons/pause.svg
        ${PROJECT_SOURCE_DIR}/assets/icons/pencil-simple.svg
        ${PROJECT_SOURCE_DIR}/assets/icons/play.svg
        ${PROJECT_SOURCE_DIR}/assets/icons/plus.svg
        ${PROJECT_SOURCE_DIR}/assets/icons/record.svg
        ${PROJECT_SOURCE_DIR}/assets/icons/repeat.svg
        ${PROJECT_SOURCE_DIR}/assets/icons/stop.svg
        ${PROJECT_SOURCE_DIR}/assets/icons/trash.svg
        ${PROJECT_SOURCE_DIR}/assets/icons/x.svg
        ${PROJECT_SOURCE_DIR}/assets/images/grm-equations.svg)

add_library(grms_ui STATIC
    ${PROJECT_SOURCE_DIR}/app/style/assets.cpp
    ${PROJECT_SOURCE_DIR}/app/style/icon_library.cpp
    ${PROJECT_SOURCE_DIR}/app/style/studio_look_and_feel.cpp
    ${PROJECT_SOURCE_DIR}/app/style/typefaces.cpp
    ${PROJECT_SOURCE_DIR}/app/widgets/conductor_panel.cpp
    ${PROJECT_SOURCE_DIR}/app/widgets/conductor_strip.cpp
    ${PROJECT_SOURCE_DIR}/app/widgets/equations_panel.cpp
    ${PROJECT_SOURCE_DIR}/app/widgets/icon_button.cpp
    ${PROJECT_SOURCE_DIR}/app/widgets/knob.cpp
    ${PROJECT_SOURCE_DIR}/app/widgets/master_card.cpp
    ${PROJECT_SOURCE_DIR}/app/widgets/name_label.cpp
    ${PROJECT_SOURCE_DIR}/app/widgets/modal.cpp
    ${PROJECT_SOURCE_DIR}/app/widgets/panel.cpp
    ${PROJECT_SOURCE_DIR}/app/widgets/part_miniature.cpp
    ${PROJECT_SOURCE_DIR}/app/widgets/peak_meter.cpp
    ${PROJECT_SOURCE_DIR}/app/widgets/didgeridoo_controls.cpp
    ${PROJECT_SOURCE_DIR}/app/widgets/hand_pan_controls.cpp
    ${PROJECT_SOURCE_DIR}/app/widgets/instrument_controls.cpp
    ${PROJECT_SOURCE_DIR}/app/widgets/instrument_panel.cpp
    ${PROJECT_SOURCE_DIR}/app/widgets/room_view.cpp
    ${PROJECT_SOURCE_DIR}/app/widgets/place_view.cpp
    ${PROJECT_SOURCE_DIR}/app/widgets/room_creator.cpp
    ${PROJECT_SOURCE_DIR}/app/widgets/section_card.cpp
    ${PROJECT_SOURCE_DIR}/app/widgets/player_card.cpp
    ${PROJECT_SOURCE_DIR}/app/widgets/removal_question.cpp
    ${PROJECT_SOURCE_DIR}/app/widgets/stand_column.cpp
    ${PROJECT_SOURCE_DIR}/app/widgets/instrument_picture.cpp
    ${PROJECT_SOURCE_DIR}/app/widgets/load_bar.cpp
    ${PROJECT_SOURCE_DIR}/app/widgets/load_card.cpp
    ${PROJECT_SOURCE_DIR}/app/widgets/load_chooser.cpp
    ${PROJECT_SOURCE_DIR}/app/widgets/choice_stepper.cpp
    ${PROJECT_SOURCE_DIR}/app/widgets/split_handle.cpp
    ${PROJECT_SOURCE_DIR}/app/widgets/variant_tabs.cpp
    ${PROJECT_SOURCE_DIR}/app/widgets/repeat_order.cpp
    ${PROJECT_SOURCE_DIR}/app/widgets/chip_button.cpp
    ${PROJECT_SOURCE_DIR}/app/widgets/choice_dialog.cpp
    ${PROJECT_SOURCE_DIR}/app/widgets/top_bar.cpp
    ${PROJECT_SOURCE_DIR}/app/widgets/transport_bar.cpp
    ${PROJECT_SOURCE_DIR}/app/roll/didgeridoo_roll.cpp
    ${PROJECT_SOURCE_DIR}/app/roll/hand_pan_roll.cpp
    ${PROJECT_SOURCE_DIR}/app/roll/lane_painter.cpp
    ${PROJECT_SOURCE_DIR}/app/roll/lane_curve.cpp
    ${PROJECT_SOURCE_DIR}/app/roll/lane_profiles.cpp
    ${PROJECT_SOURCE_DIR}/app/roll/profile_chip.cpp
    ${PROJECT_SOURCE_DIR}/app/roll/roll_panel.cpp
    ${PROJECT_SOURCE_DIR}/app/roll/roll_header.cpp
    ${PROJECT_SOURCE_DIR}/app/roll/roll_painter.cpp
    ${PROJECT_SOURCE_DIR}/app/roll/ghost_painter.cpp
    ${PROJECT_SOURCE_DIR}/app/roll/roll_navigator.cpp
    ${PROJECT_SOURCE_DIR}/app/roll/roll_toolbar.cpp
    ${PROJECT_SOURCE_DIR}/app/room/didgeridoo_figure.cpp
    ${PROJECT_SOURCE_DIR}/app/room/hand_pan_figure.cpp
    ${PROJECT_SOURCE_DIR}/app/room/instrument_figure.cpp
    ${PROJECT_SOURCE_DIR}/app/room/instrument_figures.cpp
    ${PROJECT_SOURCE_DIR}/app/room/stand_guides.cpp
    ${PROJECT_SOURCE_DIR}/app/room/floor_shadow.cpp
    ${PROJECT_SOURCE_DIR}/app/room/head_dial.cpp
    ${PROJECT_SOURCE_DIR}/app/room/room_camera.cpp
    ${PROJECT_SOURCE_DIR}/app/audio/audio_thread_priority.cpp
    ${PROJECT_SOURCE_DIR}/app/audio/studio_audio.cpp
    ${PROJECT_SOURCE_DIR}/app/preferences/studio_preferences.cpp
    ${PROJECT_SOURCE_DIR}/app/project/project_document.cpp
    ${PROJECT_SOURCE_DIR}/app/project/studio_menu.cpp
    ${PROJECT_SOURCE_DIR}/app/studio_view.cpp
    ${PROJECT_SOURCE_DIR}/app/studio_window.cpp
    ${PROJECT_SOURCE_DIR}/app/studio_application.cpp)
target_link_libraries(grms_ui
    PUBLIC  grms_kit grms_juce grms_session grms_sadie2
    PRIVATE grms_ui_assets grms_warnings)
# the helpers of the audio thread raised to its class: MMCSS (avrt) on Windows
if(WIN32)
    target_link_libraries(grms_ui PRIVATE avrt)
endif()

# the application: a window on the sound card (the heads read from the build's folder until it is packaged)
add_executable(grm_studio WIN32 MACOSX_BUNDLE ${PROJECT_SOURCE_DIR}/app/main.cpp)
target_link_libraries(grm_studio PRIVATE grms_ui grms_warnings)
