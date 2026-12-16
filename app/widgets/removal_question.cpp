// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/widgets/removal_question.hpp"

#include <utility>

#include "app/widgets/asker.hpp"

namespace grms::ui
{
void RemovalQuestion::ask(juce::Component& from, const juce::String& what, std::function<void()> remove)
{
    auto* asker = dynamic_cast<Asker*>(&from); // the Asker itself, or the one it lies in
    if (asker == nullptr)
        asker = from.findParentComponentOfClass<Asker>();
    if (asker == nullptr)
    {
        remove();
        return;
    }
    asker->ask("Remove", what + "\n\nUndo brings it back.", {"Remove", "Cancel"},
               [asking = juce::Component::SafePointer<juce::Component>(&from), remove = std::move(remove)](int answer) {
                   if (answer == 0 && asking != nullptr)
                       remove();
               });
}
} // namespace grms::ui
