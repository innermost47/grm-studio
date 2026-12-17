// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/roll/didgeridoo_roll.hpp"

#include <algorithm>
#include <variant>
#include <vector>

#include "app/roll/lane_span.hpp"
#include "constants/feel.hpp"
#include "constants/ui/colours.hpp"
#include "constants/ui/feel_roll.hpp"
#include "constants/ui/sizes.hpp"
#include "instruments/didgeridoo/didgeridoo_feel.hpp"
#include "instruments/didgeridoo/didgeridoo_lanes.hpp"
#include "instruments/didgeridoo/didgeridoo_profiles.hpp"
#include "models/didgeridoo/didgeridoo_body.hpp"
#include "modules/feel/feel_editor.hpp"
#include "modules/feel/feel_part.hpp"
#include "modules/feel/feel_profiles.hpp"

namespace grms::ui
{
namespace
{
// what the didgeridoo says to the Feel (its lanes, its shapes), made once
const didgeridoo::DidgeridooFeel& feel_of_didgeridoo()
{
    static const didgeridoo::DidgeridooFeel feel;
    return feel;
}
} // namespace


DidgeridooRoll::DidgeridooRoll(StudioAudio& audio)
    : audio_(audio), filed_(didgeridoo::DidgeridooLanes::COUNT), frames_(this, [this](double seconds) { advance(seconds); })
{
    setWantsKeyboardFocus(true);
    const std::vector<feel::FeelProfile>& all = didgeridoo::DidgeridooProfiles::all();
    for (std::size_t p = 0; p < all.size(); ++p)
        filed_[feel::FeelProfiles::lane_of(all[p])].push_back(p);
    for (std::size_t lane = 0; lane < filed_.size(); ++lane)
    {
        std::vector<const feel::FeelProfile*> filed;
        for (const std::size_t p : filed_[lane])
            filed.push_back(&all[p]);
        auto& beside = *profiles_.emplace_back(
            std::make_unique<LaneProfiles>(filed, feel_of_didgeridoo(), lane, juce::Colour(colours::DIDGERIDOO)));
        beside.on_pick = [this, lane](std::size_t index) { write(filed_[lane][index]); };
        beside.on_reset = [this, lane] { clear(lane); };
        addAndMakeVisible(beside);
    }
}

void DidgeridooRoll::show(std::size_t instrument, int part)
{
    instrument_ = instrument;
    part_ = part;
    shown_ = read();
    playhead_ = playing_beat();
    choose({});
}

KnotSpan DidgeridooRoll::target(const didgeridoo::DidgeridooPart& part) const
{
    if (!chosen_.empty())
        return chosen_;
    return {0, feel::FeelPart::knot_count(didgeridoo::DidgeridooLanes::beats(part.signature, part.bars))};
}

void DidgeridooRoll::offer_profiles()
{
    for (auto& beside : profiles_)
        beside->offer(shown_.has_value());
}

void DidgeridooRoll::choose(KnotSpan span)
{
    chosen_ = span;
    offer_profiles();
    repaint();
}

void DidgeridooRoll::edit(const std::function<bool(didgeridoo::DidgeridooPart&)>& change)
{
    StudioSession* session = audio_.session();
    if (session == nullptr || !shown_)
        return;
    const auto* body =
        std::get_if<didgeridoo::DidgeridooBody>(&session->setup().project.instruments[instrument_].body);
    if (body == nullptr)
        return;
    std::vector<didgeridoo::DidgeridooPart> parts = body->parts;
    if (!change(parts[static_cast<std::size_t>(part_)]))
        return;
    session->set_parts(instrument_, parts); // one step of its history, heard from the next block
    shown_ = read();
    repaint();
}

void DidgeridooRoll::write(std::size_t index)
{
    const std::vector<feel::FeelProfile>& profiles = didgeridoo::DidgeridooProfiles::all();
    if (index < profiles.size())
        edit([&](didgeridoo::DidgeridooPart& part) {
            return feel::FeelProfiles::apply(part.lanes, feel_of_didgeridoo(), part.signature, profiles[index],
                                             target(part).first, target(part).count);
        });
}

void DidgeridooRoll::clear(std::size_t lane)
{
    edit([&](didgeridoo::DidgeridooPart& part) {
        const KnotSpan span = target(part);
        feel::FeelEditor::clear(part.lanes, feel_of_didgeridoo(), lane, span.first, span.end());
        return true;
    });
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
    // the stretch forgotten when the part shortened under it
    if (!shown_ || chosen_.end() > feel::FeelPart::knot_count(
                                       didgeridoo::DidgeridooLanes::beats(shown_->signature, shown_->bars)))
        chosen_ = {};
    offer_profiles();
    repaint();
}

juce::Rectangle<int> DidgeridooRoll::lanes_area() const
{
    return getLocalBounds().withTrimmedRight(column_ > 0 ? column_ + spacing::MD : 0);
}

void DidgeridooRoll::resized()
{
    // the narrowest column where every lane's profiles fit in the rows its height holds, within its share of the roll
    column_ = 0;
    const int lane = static_cast<int>(painter().lane(0).getHeight());
    const int rows = std::max(1, (lane + spacing::SM) / (feel_roll::PROFILE_HEIGHT + spacing::SM));
    const int widest = static_cast<int>(static_cast<float>(getWidth()) * feel_roll::PROFILES_SHARE);
    int width = 0;
    const auto fits = [&](int w) {
        return std::all_of(profiles_.begin(), profiles_.end(),
                           [&](auto& beside) { return beside->rows_in(w) <= rows; });
    };
    while (width < widest && !fits(width))
        width += spacing::MD;
    column_ = std::min(width, widest);
    const LanePainter lanes = painter();
    for (std::size_t l = 0; l < profiles_.size(); ++l)
    {
        const auto band = lanes.lane(l).toNearestInt();
        profiles_[l]->setBounds(getWidth() - column_, band.getY(), column_, band.getHeight());
    }
}

LanePainter DidgeridooRoll::painter() const
{
    return {lanes_area().toFloat(), didgeridoo::DidgeridooLanes::COUNT,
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
    if (!chosen_.empty())
        lanes.paint_chosen(g, static_cast<double>(chosen_.first) / feel::KNOTS_PER_BEAT,
                           static_cast<double>(chosen_.end()) / feel::KNOTS_PER_BEAT);
    if (playhead_)
        lanes.paint_playhead(g, *playhead_);
}

void DidgeridooRoll::mouseDown(const juce::MouseEvent& event)
{
    dragged_from_.reset();
    const LanePainter lanes = painter();
    if (shown_ && lanes.ruler().contains(event.position))
        dragged_from_ = lanes.beat_at(event.position.x);
}

void DidgeridooRoll::mouseDrag(const juce::MouseEvent& event)
{
    if (!dragged_from_ || !shown_ || !event.mouseWasDraggedSinceMouseDown())
        return;
    const LanePainter lanes = painter();
    choose(LaneSpan::between(*dragged_from_, lanes.beat_at(event.position.x), shown_->signature,
                             didgeridoo::DidgeridooLanes::beats(shown_->signature, shown_->bars)));
}

void DidgeridooRoll::mouseUp(const juce::MouseEvent& event)
{
    if (dragged_from_ && shown_ && !event.mouseWasDraggedSinceMouseDown()) // a click: its bar
        choose(LaneSpan::bar(*dragged_from_, shown_->signature,
                             didgeridoo::DidgeridooLanes::beats(shown_->signature, shown_->bars)));
    dragged_from_.reset();
}

bool DidgeridooRoll::keyPressed(const juce::KeyPress& key)
{
    if (key == juce::KeyPress::escapeKey)
    {
        if (!chosen_.empty())
            choose({});
        else if (on_leave)
            on_leave();
        return true;
    }
    return false;
}
} // namespace grms::ui
