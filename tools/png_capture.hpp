// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A component drawn into a PNG file, for Anthony's eye (shared by the tools that render the interface).
#pragma once

#include <cstdio>

#include <juce_gui_basics/juce_gui_basics.h>

namespace grms::tools
{
inline constexpr float CAPTURE_SCALE = 2.0f; // sharp on a high-density screen

// `component` drawn at CAPTURE_SCALE into `path`; whether the file was written
inline bool capture_png(juce::Component& component, const juce::File& path)
{
    path.getParentDirectory().createDirectory();
    const juce::Image image = component.createComponentSnapshot(component.getLocalBounds(), true, CAPTURE_SCALE);
    path.deleteFile();
    juce::FileOutputStream stream(path);
    if (!stream.openedOk() || !juce::PNGImageFormat().writeImageToStream(image, stream))
        return false;
    std::printf("%s\n", path.getFullPathName().toRawUTF8());
    return true;
}
} // namespace grms::tools
