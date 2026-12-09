// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The design system on one page (tools/design_system_sheet.hpp), saved for Anthony to look at:
// renders/design_system.png at the root. Usage: render_design_system [out.png]
#include <juce_gui_basics/juce_gui_basics.h>

#include "tools/design_system_sheet.hpp"
#include "tools/png_capture.hpp"

int main(int argc, char** argv)
{
    const juce::ScopedJuceInitialiser_GUI juce;
    const juce::File out =
        argc > 1 ? juce::File::getCurrentWorkingDirectory().getChildFile(argv[1])
                 : juce::File(GRMS_RENDERS_DIR).getChildFile("design_system.png");
    grms::tools::DesignSystemSheet sheet;
    return grms::tools::capture_png(sheet, out) ? 0 : 1;
}
