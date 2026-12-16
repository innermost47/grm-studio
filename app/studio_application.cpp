// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/studio_application.hpp"

#include <algorithm>
#include <thread>

#include "constants/handpan/scales.hpp"
#include "constants/session.hpp"
#include "constants/ui/conductor.hpp"
#include "models/section.hpp"
#include "models/room_finish.hpp"
#include "scene/room/room_finishes.hpp"

namespace grms::ui
{
StudioSetup StudioApplication::first_setup()
{
    StudioSetup setup;
    setup.room_name = session::FIRST_ROOM_NAME;
    setup.room = RoomFinishes::finished(session::FIRST_ROOM_SIZE, RoomFinish::studio);
    // half the hardware threads (the other half are their twins on the same cores), eight at most
    setup.threads = std::clamp<std::size_t>(std::thread::hardware_concurrency() / 2, 1, session::THREADS_MAX);
    setup.listener = session::FIRST_LISTENER;
    handpan::PlacedHandPan pan;
    pan.settings.notes.assign(handpan::D_KURD.begin(), handpan::D_KURD.end());
    pan.pose = session::FIRST_HAND_PAN;
    setup.hand_pans.push_back(pan);
    Section first; // one card to start from
    first.name = "A";
    first.bars = conductor::SECTION_BARS_DEFAULT;
    setup.conductor.sections.push_back(first);
    return setup;
}

void StudioApplication::initialise(const juce::String&)
{
    preferences_ = std::make_unique<StudioPreferences>(StudioPreferences::user_file());
    look_ = std::make_unique<StudioLookAndFeel>();
    juce::LookAndFeel::setDefaultLookAndFeel(look_.get());
    audio_ = std::make_unique<StudioAudio>(first_setup());
    window_ = std::make_unique<StudioWindow>(*audio_, preferences_->window_state());
    if (const int height = preferences_->conductor_height(); height > 0)
        window_->view().set_conductor_height(height);
    audio_->on_session = [this] { window_->view().refresh(); };
}

void StudioApplication::shutdown()
{
    if (window_ != nullptr)
    {
        preferences_->set_window_state(window_->getWindowStateAsString());
        preferences_->set_conductor_height(window_->view().conductor_height());
    }
    window_.reset();
    audio_.reset();
    juce::LookAndFeel::setDefaultLookAndFeel(nullptr);
    look_.reset();
    preferences_.reset();
}
} // namespace grms::ui
