// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/room/instrument_figures.hpp"

#include <variant>

#include "app/room/didgeridoo_figure.hpp"
#include "app/room/hand_pan_figure.hpp"
#include "instruments/handpan/handpan_instrument.hpp"

namespace grms::ui
{
namespace
{
// a picture shows a didgeridoo across: its bore turned to the eyes' right
constexpr double ACROSS = -90.0; // degrees of yaw
} // namespace

std::unique_ptr<InstrumentFigure> InstrumentFigures::in_room(const StudioSession& session, std::size_t instrument)
{
    if (!session.loaded(instrument))
        return nullptr;
    const PlacedInstrument& placed = session.setup().project.instruments[instrument];
    if (std::holds_alternative<handpan::HandPanBody>(placed.body))
    {
        const auto model = session.hand_pan(instrument);
        return model != nullptr ? std::make_unique<HandPanFigure>(model->sound(), placed.pose, instrument) : nullptr;
    }
    const auto& didgeridoo = std::get<didgeridoo::DidgeridooBody>(placed.body);
    return std::make_unique<DidgeridooFigure>(didgeridoo.design, placed.pose, didgeridoo.supported, instrument);
}

std::unique_ptr<InstrumentFigure> InstrumentFigures::alone(const StudioSession& session, std::size_t instrument)
{
    const PlacedInstrument& placed = session.setup().project.instruments.at(instrument);
    if (const auto* pan = std::get_if<handpan::HandPanBody>(&placed.body))
    {
        const auto model = session.hand_pan(instrument);
        return std::make_unique<HandPanFigure>(
            model != nullptr ? model->sound()
                             : handpan::HandpanInstrument::solve(pan->settings, session.setup().sample_rate).sound(),
            Pose{}, instrument);
    }
    // at its slope, no stand under it: the picture has no floor
    const auto& didgeridoo = std::get<didgeridoo::DidgeridooBody>(placed.body);
    return std::make_unique<DidgeridooFigure>(didgeridoo.design, Pose{{}, ACROSS, placed.pose.pitch}, false,
                                              instrument);
}
} // namespace grms::ui
