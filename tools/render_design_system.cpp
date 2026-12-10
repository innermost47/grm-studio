// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The design system's pages, saved for Anthony to look at in renders/ at the root: the foundations
// (tools/design_system_sheet.hpp) in design_system.png, the components (tools/components_sheet.hpp) in
// design_components.png.
#include <juce_gui_basics/juce_gui_basics.h>

#include "tools/components_sheet.hpp"
#include "tools/design_system_sheet.hpp"
#include "tools/png_capture.hpp"

int main()
{
    const juce::ScopedJuceInitialiser_GUI juce;
    const juce::File renders(GRMS_RENDERS_DIR);
    grms::tools::DesignSystemSheet foundations;
    grms::tools::ComponentsSheet components;
    const bool written = grms::tools::capture_png(foundations, renders.getChildFile("design_system.png")) &&
                         grms::tools::capture_png(components, renders.getChildFile("design_components.png"));
    return written ? 0 : 1;
}
