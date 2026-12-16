// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A question asked in a modal (app/widgets/modal.hpp): a message, and its answers as buttons along the bottom, from
// the right, the first the one most asked for (accent). Its height is the message's, wrapped at the width it is
// given, and a button's.
#pragma once

#include <functional>
#include <memory>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

namespace grms::ui
{
class ChoiceDialog : public juce::Component
{
public:
    ChoiceDialog(const juce::String& message, const juce::StringArray& answers);

    // the answer clicked, by its place in `answers`
    std::function<void(int)> on_answer;

    // the height it asks for at `width`
    int preferred_height(int width) const;

    // answer `index`'s button (tests)
    juce::Button& answer(int index) { return *buttons_.at(static_cast<std::size_t>(index)); }

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    juce::TextLayout layout(float width) const;

    juce::String message_;
    std::vector<std::unique_ptr<juce::TextButton>> buttons_;
};
} // namespace grms::ui
