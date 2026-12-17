// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The didgeridoo roll (ticket 16g; Anthony, 17/12/2026: its lanes stacked on one time axis, profiles first): a part of
// a didgeridoo of the session, its seven Feel lanes (instruments/didgeridoo/didgeridoo_lanes.hpp: Breath, Vowel, Lips,
// Toot, Voice, Pitch, Nose) drawn across the whole part (app/roll/lane_painter.hpp) in the didgeridoo's tint, the
// spans of their recipes named, the playhead following the transport; read again whenever the part changes (the
// header's bars or signature, an undo). Refreshed at the screen's rhythm (VBlankAttachment, through its panel).
// Escape leaves.
#pragma once

#include <cstddef>
#include <optional>

#include "app/audio/studio_audio.hpp"
#include "app/roll/kind_roll.hpp"
#include "app/roll/lane_painter.hpp"
#include "models/didgeridoo/didgeridoo_part.hpp"

namespace grms::ui
{
class DidgeridooRoll final : public KindRoll
{
public:
    explicit DidgeridooRoll(StudioAudio& audio);

    void show(std::size_t instrument, int part) override;
    void advance(double seconds) override;

    // no command on a stretch yet (16g: the profiles, then the stretches copied, pasted, cloned, cleared)
    bool offers(RollToolbar::Command) const override { return false; }
    void command(RollToolbar::Command) override {}

    // the part shown (none: the card rests), and where the playhead is in it (none: stopped), for tests and tools
    const std::optional<didgeridoo::DidgeridooPart>& shown() const { return shown_; }
    std::optional<double> playhead() const { return playhead_; }
    // where its lanes lie
    LanePainter painter() const;

    void paint(juce::Graphics& g) override;
    bool keyPressed(const juce::KeyPress& key) override;

private:
    // the part as the session has it now (none: none)
    std::optional<didgeridoo::DidgeridooPart> read() const;
    // where the playhead is in the part, if the part plays
    std::optional<double> playing_beat() const;

    StudioAudio& audio_;
    std::optional<didgeridoo::DidgeridooPart> shown_;
    std::optional<double> playhead_;
};
} // namespace grms::ui
