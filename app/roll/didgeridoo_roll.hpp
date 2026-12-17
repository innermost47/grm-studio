// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The didgeridoo roll (ticket 16g; Anthony, 17/12/2026: its lanes stacked on one time axis, profiles first): a part of
// a didgeridoo of the session, its seven Feel lanes (instruments/didgeridoo/didgeridoo_lanes.hpp: Breath, Vowel, Lips,
// Toot, Voice, Pitch, Nose) drawn across the whole part (app/roll/lane_painter.hpp) in the didgeridoo's tint, the
// spans of their recipes named, the playhead following the transport; read again whenever the part changes (the
// header's bars or signature, an undo). Refreshed at the screen's rhythm (its own VBlankAttachment, as the hand pan roll's).
// A stretch chosen on the ruler (dragged over whole beats, or a bar by a click: app/roll/lane_span.hpp; with none, the
// whole part is the target); beside each
// lane its profiles (app/roll/lane_profiles.hpp: each filed under the lane of its first recipe) and its Reset. A
// profile written on the stretch (modules/feel/feel_profiles.hpp), or the lane brought back to rest on it
// (modules/feel/feel_editor.hpp), is one step of the session's history, heard from the next block. Escape forgets the
// stretch, then leaves.
#pragma once

#include <cstddef>
#include <functional>
#include <memory>
#include <optional>
#include <vector>

#include "app/audio/studio_audio.hpp"
#include "app/roll/kind_roll.hpp"
#include "app/roll/lane_painter.hpp"
#include "app/roll/lane_profiles.hpp"
#include "models/ui/knot_span.hpp"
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
    // the stretch chosen (none: empty), and lane `lane`'s profiles offered on it
    KnotSpan chosen() const { return chosen_; }
    LaneProfiles& profiles(std::size_t lane) { return *profiles_[lane]; }
    // the didgeridoo's profiles filed beside lane `lane` (their places among all of them)
    const std::vector<std::size_t>& filed(std::size_t lane) const { return filed_[lane]; }
    // profile `index` of the didgeridoo's written on the stretch chosen; lane `lane` brought back to rest on it
    void write(std::size_t index);
    void clear(std::size_t lane);

    void paint(juce::Graphics& g) override;
    void resized() override;
    bool keyPressed(const juce::KeyPress& key) override;
    void mouseDown(const juce::MouseEvent& event) override;
    void mouseDrag(const juce::MouseEvent& event) override;
    void mouseUp(const juce::MouseEvent& event) override;

private:
    // the part as the session has it now (none: none)
    std::optional<didgeridoo::DidgeridooPart> read() const;
    // where the playhead is in the part, if the part plays
    std::optional<double> playing_beat() const;
    // the stretch chosen (none: the whole part is the target), the palette offered on it
    void choose(KnotSpan span);
    // the knots a profile or a Reset acts on: the stretch chosen, else all of `part` (Anthony, 17/12/2026)
    KnotSpan target(const didgeridoo::DidgeridooPart& part) const;
    // the profiles offered as soon as a part is shown
    void offer_profiles();

    // the part shown changed by `change` (false: unchanged), one step of the session's history
    void edit(const std::function<bool(didgeridoo::DidgeridooPart&)>& change);
    // where the lanes are drawn: left of their profiles
    juce::Rectangle<int> lanes_area() const;

    StudioAudio& audio_;
    std::optional<didgeridoo::DidgeridooPart> shown_;
    std::optional<double> playhead_;
    std::vector<std::unique_ptr<LaneProfiles>> profiles_; // one for each lane
    std::vector<std::vector<std::size_t>> filed_;
    int column_ = 0; // px: the profiles' width, right of the lanes
    KnotSpan chosen_;
    std::optional<double> dragged_from_; // the beat the ruler was pressed at

    juce::VBlankAttachment frames_; // the last member: its frames come once the rest is built
};
} // namespace grms::ui
