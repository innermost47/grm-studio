// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/studio_view.hpp"

#include "constants/ui/colours.hpp"
#include "constants/ui/conductor.hpp"
#include "constants/ui/room_view.hpp"
#include "constants/ui/studio_layout.hpp"

namespace grms::ui
{
StudioView::StudioView(StudioAudio& audio) : audio_(audio), top_bar_(audio), room_(audio), conductor_(audio), panel_(audio)
{
    addAndMakeVisible(top_bar_);
    addAndMakeVisible(room_);
    addAndMakeVisible(conductor_);
    addAndMakeVisible(panel_);
    top_bar_.on_settings = [this] { open_settings(); };
    room_.on_moved = [this] { panel_.refresh(); };
    setWantsKeyboardFocus(true);
}

void StudioView::refresh()
{
    room_.refresh();
    conductor_.refresh();
    panel_.refresh();
    top_bar_.repaint();
}

void StudioView::advance(double seconds)
{
    top_bar_.advance(seconds);
    room_.advance(seconds);
    conductor_.advance(seconds);
    panel_.advance(seconds);
}

void StudioView::paint(juce::Graphics& g) { g.fillAll(juce::Colour(colours::WINDOW)); }

void StudioView::resized()
{
    auto area = getLocalBounds();
    top_bar_.setBounds(area.removeFromTop(TopBar::preferred_height()));
    panel_.setBounds(area.removeFromRight(layout::SIDE_COLUMN));
    conductor_.setBounds(area.removeFromBottom(conductor::PANEL_HEIGHT));
    room_.setBounds(area);
    if (settings_ != nullptr)
        settings_->setBounds(getLocalBounds());
}

bool StudioView::keyPressed(const juce::KeyPress& key)
{
    StudioSession* session = audio_.session();
    const juce::juce_wchar c = key.getTextCharacter();
    if (session == nullptr || session->setup().hand_pans.empty() || c < '1' || c > '9')
        return false;
    const auto field = static_cast<std::size_t>(c - '1');
    const std::vector<int>& notes = session->setup().hand_pans.front().settings.notes;
    if (field >= notes.size())
        return false;
    audio_.play(0, notes[field], room_view::STRIKE_VELOCITY);
    return true;
}

void StudioView::open_settings()
{
    device_selector_ = std::make_unique<juce::AudioDeviceSelectorComponent>(audio_.devices(), 0, 0, 2, 2, true,
                                                                            false, true, false);
    settings_ = std::make_unique<Modal>("Sound card", *device_selector_, layout::SETTINGS_HEIGHT);
    // closed after the click that asks it has returned (the modal's button is inside it)
    settings_->on_close = [this] {
        juce::MessageManager::callAsync([view = juce::Component::SafePointer<StudioView>(this)] {
            if (view != nullptr)
                view->close_settings();
        });
    };
    addAndMakeVisible(*settings_);
    settings_->setBounds(getLocalBounds());
}

void StudioView::close_settings()
{
    settings_.reset();
    device_selector_.reset();
    grabKeyboardFocus();
}
} // namespace grms::ui
