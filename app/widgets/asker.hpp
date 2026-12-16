// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Whoever can put a question to the user (app/studio_view.hpp: in a modal over the view). A widget finds it among
// its parents (juce::Component::findParentComponentOfClass), so nothing has to hand it down.
#pragma once

#include <functional>

#include <juce_gui_basics/juce_gui_basics.h>

namespace grms::ui
{
class Asker
{
public:
    virtual ~Asker() = default;

    // `message` asked under `title`; `answered` gets the place of the answer clicked in `answers`, or -1 when the
    // question is closed unanswered
    virtual void ask(const juce::String& title, const juce::String& message, const juce::StringArray& answers,
                     std::function<void(int)> answered) = 0;
};
} // namespace grms::ui
