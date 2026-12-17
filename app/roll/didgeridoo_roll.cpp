// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/roll/didgeridoo_roll.hpp"

#include <variant>

#include "constants/ui/colours.hpp"
#include "instruments/didgeridoo/didgeridoo_lanes.hpp"
#include "models/didgeridoo/didgeridoo_body.hpp"

namespace grms::ui
{
DidgeridooRoll::DidgeridooRoll(StudioAudio& audio) : audio_(audio) { setWantsKeyboardFocus(true); }

void DidgeridooRoll::show(std::size_t instrument, int part)
{
    instrument_ = instrument;
    part_ = part;
    shown_ = read();
    playhead_ = playing_beat();
    repaint();
}

std::optional<didgeridoo::DidgeridooPart> DidgeridooRoll::read() const
{
    const StudioSession* session = audio_.session();
    if (session == nullptr || instrument_ >= session->setup().project.instruments.size())
        return std::nullopt;
    const auto* body =
        std::get_if<didgeridoo::DidgeridooBody>(&session->setup().project.instruments[instrument_].body);
    if (body == nullptr || part_ < 0 || part_ >= static_cast<int>(body->parts.size()))
        return std::nullopt;
    return body->parts[static_cast<std::size_t>(part_)];
}

std::optional<double> DidgeridooRoll::playing_beat() const
{
    StudioSession* session = audio_.session();
    if (session == nullptr || !shown_)
        return std::nullopt;
    const Transport& transport = session->transport();
    const double beat = transport.shown_beat();
    if (!transport.shown_playing() && beat <= 0.0)
        return std::nullopt;
    const double in_part = session->part_beat(instrument_, part_, beat);
    return in_part >= 0.0 ? std::optional<double>(in_part) : std::nullopt;
}

void DidgeridooRoll::advance(double)
{
    std::optional<didgeridoo::DidgeridooPart> now = read();
    const std::optional<double> playing = playing_beat();
    if (now == shown_ && playing == playhead_)
        return;
    shown_ = std::move(now);
    playhead_ = playing;
    repaint();
}

LanePainter DidgeridooRoll::painter() const
{
    return {getLocalBounds().toFloat(), didgeridoo::DidgeridooLanes::COUNT,
            shown_ ? didgeridoo::DidgeridooLanes::beats(shown_->signature, shown_->bars) : 0.0,
            shown_ ? shown_->signature : TimeSignature{}};
}

void DidgeridooRoll::paint(juce::Graphics& g)
{
    if (!shown_)
        return;
    const LanePainter lanes = painter();
    const auto specs = didgeridoo::DidgeridooLanes::specs();
    lanes.paint_grid(g, specs);
    for (std::size_t l = 0; l < specs.size(); ++l)
        lanes.paint_lane(g, l, specs[l], shown_->lanes, juce::Colour(colours::DIDGERIDOO));
    if (playhead_)
        lanes.paint_playhead(g, *playhead_);
}

bool DidgeridooRoll::keyPressed(const juce::KeyPress& key)
{
    if (key == juce::KeyPress::escapeKey)
    {
        if (on_leave)
            on_leave();
        return true;
    }
    return false;
}
} // namespace grms::ui
