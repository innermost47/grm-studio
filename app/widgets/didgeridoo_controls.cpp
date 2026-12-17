// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/widgets/didgeridoo_controls.hpp"

#include <algorithm>
#include <cmath>
#include <variant>

#include "constants/ui/stand.hpp"

namespace grms::ui
{
namespace
{
juce::String millimetres(double metres) { return juce::String(static_cast<int>(std::lround(metres * 1000.0))) + " mm"; }

// a value stepped on a grid of `step`, from where it is
double stepped(double value, double step, int steps) { return std::round(value / step + steps) * step; }
} // namespace

DidgeridooControls::DidgeridooControls(StudioAudio& audio)
    : InstrumentControls(audio), length_("Length of its bore: scroll, or click either side"),
      mouth_("Diameter of its mouth: scroll, or click either side"),
      end_("Diameter of its open end: scroll, or click either side"),
      flare_("Where its bore starts to flare, from the mouth: scroll, or click either side"),
      wall_("Its wall, smooth or gnawed by termites: scroll, or click either side"),
      tree_("The tree the termites gnawed: scroll, or click either side"), worker_(holder_)
{
    length_.on_step = [this](int step) {
        didgeridoo::BoreDesign design = base();
        design.length = stepped(design.length, stand::BORE_LENGTH_STEP, step);
        ask(design);
    };
    mouth_.on_step = [this](int step) {
        didgeridoo::BoreDesign design = base();
        design.mouth_diameter = stepped(design.mouth_diameter, stand::BORE_DIAMETER_STEP, step);
        ask(design);
    };
    end_.on_step = [this](int step) {
        didgeridoo::BoreDesign design = base();
        design.end_diameter = stepped(design.end_diameter, stand::BORE_DIAMETER_STEP, step);
        ask(design);
    };
    flare_.on_step = [this](int step) {
        didgeridoo::BoreDesign design = base();
        design.flare_start = stepped(design.flare_start, stand::FLARE_STEP, step);
        ask(design);
    };
    wall_.on_step = [this](int) {
        if (const auto* b = body())
            set_wall(b->wall == didgeridoo::BoreWall::smooth ? didgeridoo::BoreWall::termite
                                                             : didgeridoo::BoreWall::smooth,
                     b->tree);
    };
    tree_.on_step = [this](int step) {
        if (const auto* b = body(); b != nullptr && (step > 0 || b->tree > 0))
            set_wall(b->wall, step > 0 ? b->tree + 1 : b->tree - 1);
    };
    for (ChoiceStepper* stepper : {&length_, &mouth_, &end_, &flare_, &wall_, &tree_})
        add_stepper(*stepper);
}

const didgeridoo::DidgeridooBody* DidgeridooControls::body() const
{
    const StudioSession* session = audio_.session();
    if (session == nullptr || instrument_ >= session->setup().project.instruments.size())
        return nullptr;
    return std::get_if<didgeridoo::DidgeridooBody>(&session->setup().project.instruments[instrument_].body);
}

didgeridoo::BoreDesign DidgeridooControls::base() const
{
    const auto* b = body();
    return asked_ ? *asked_ : b != nullptr ? b->design : didgeridoo::BoreDesign{};
}

void DidgeridooControls::show(std::size_t instrument)
{
    if (instrument != instrument_)
        asked_.reset(); // what was asked for another didgeridoo is not this one's
    instrument_ = instrument;
    const auto* b = body();
    if (b == nullptr)
        return;
    show_design(base(), asked_.has_value());
    const bool termite = b->wall == didgeridoo::BoreWall::termite;
    wall_.show(termite ? "termite-eaten" : "smooth");
    tree_.show(termite ? juce::String(static_cast<std::int64_t>(b->tree)) : juce::String::fromUTF8("\xe2\x80\x94"),
               !termite);
    tree_.setEnabled(termite);
    resized();
    repaint();
}

void DidgeridooControls::show_design(const didgeridoo::BoreDesign& design, bool dim)
{
    length_.show(juce::String(design.length, 2) + " m", dim);
    mouth_.show(millimetres(design.mouth_diameter), dim);
    end_.show(millimetres(design.end_diameter), dim);
    flare_.show(juce::String(design.flare_start * design.length, 2) + " m", dim);
}

juce::String DidgeridooControls::summary() const
{
    const auto* b = body();
    return juce::String::fromUTF8("air column \xc2\xb7 ") +
           (b != nullptr && b->supported ? "on its stand" : "its open end on the floor");
}

int DidgeridooControls::preferred_height() const { return 6 * stand::VALUE_ROW; }

void DidgeridooControls::ask(const didgeridoo::BoreDesign& design)
{
    if (body() == nullptr)
        return;
    asked_ = design;
    worker_.request(design);
    show_design(design, true);
}

void DidgeridooControls::advance(double)
{
    const didgeridoo::HeldBore* held = worker_.take();
    if (held == nullptr || !asked_ || !(held->wanted == *asked_))
        return; // nothing held yet, or held for a bore asked for before the last
    asked_.reset();
    StudioSession* session = audio_.session();
    const auto* b = body();
    if (session != nullptr && b != nullptr)
        session->set_bore(instrument_, held->design, b->wall, b->tree);
    show(instrument_);
    changed();
}

void DidgeridooControls::set_wall(didgeridoo::BoreWall wall, std::uint64_t tree)
{
    StudioSession* session = audio_.session();
    const auto* b = body();
    if (session != nullptr && b != nullptr && session->set_bore(instrument_, b->design, wall, tree))
        changed();
}

void DidgeridooControls::resized()
{
    auto area = rows();
    for (ChoiceStepper* stepper : {&length_, &mouth_, &end_, &flare_, &wall_, &tree_})
        stepper->setBounds(value_row(area));
}

void DidgeridooControls::paint(juce::Graphics& g)
{
    paint_names(g, {{"length", &length_},
                    {"mouth", &mouth_},
                    {"open end", &end_},
                    {"flares from", &flare_},
                    {"wall", &wall_},
                    {"tree", &tree_}});
}
} // namespace grms::ui
