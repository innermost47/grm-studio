// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Every removal asked first (Anthony, 16/12/2026: a player, an instrument, a card, a part, a variant): the question
// put by the Asker the widget is or lies in (app/widgets/asker.hpp), the removal done only once the user said so, and
// only if the widget that asked is still there. A widget alone, with no Asker above it, removes at once.
#pragma once

#include <functional>

#include <juce_gui_basics/juce_gui_basics.h>

namespace grms::ui
{
class RemovalQuestion
{
public:
    // `what` ("Remove the card Intro?") asked from `from`; `remove` done once answered yes
    static void ask(juce::Component& from, const juce::String& what, std::function<void()> remove);
};
} // namespace grms::ui
