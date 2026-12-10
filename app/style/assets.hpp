// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The files embedded in the binary (assets/), found by the name they had on disk.
#pragma once

#include <memory>

#include <juce_gui_basics/juce_gui_basics.h>

namespace grms::ui
{
class Assets
{
public:
    // the SVG document embedded from `file` (its name in assets/, without the folder); null when there is none
    static std::unique_ptr<juce::XmlElement> svg(const char* file);
};
} // namespace grms::ui
