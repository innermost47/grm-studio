// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A didgeridoo picked (app/widgets/instrument_controls.hpp): its bore chosen in place, its length, the diameters of its
// mouth and its open end, where its flare starts, its wall smooth or termite-eaten and the tree the termites gnawed.
// Each step held within what was measured on a worker (instruments/didgeridoo/bore_holder.hpp: a quarter of a second
// when its shape changes), the interface never waiting: the value asked for shown dimmed until it is held, then the
// bore changed in the session, one step of the history (its voice solved again on its own worker).
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>

#include "app/widgets/instrument_controls.hpp"
#include "instruments/didgeridoo/bore_holder.hpp"
#include "kit/solver_worker.hpp"
#include "models/didgeridoo/bore_design.hpp"
#include "models/didgeridoo/didgeridoo_body.hpp"
#include "models/didgeridoo/held_bore.hpp"

namespace grms::ui
{
class DidgeridooControls final : public InstrumentControls
{
public:
    explicit DidgeridooControls(StudioAudio& audio);

    void show(std::size_t instrument) override;
    juce::String summary() const override;
    int preferred_height() const override;
    // the bore held, once it is, changed in the session
    void advance(double seconds) override;

    ChoiceStepper& length() { return length_; }
    ChoiceStepper& mouth() { return mouth_; }
    ChoiceStepper& end() { return end_; }
    ChoiceStepper& flare() { return flare_; }
    ChoiceStepper& wall() { return wall_; }
    ChoiceStepper& tree() { return tree_; }
    // whether a bore asked for is still being held
    bool holding() const { return asked_.has_value(); }
    // blocks until the bore asked for is held (tests, offline renders)
    void wait_held() const { worker_.wait_idle(); }

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    // the didgeridoo shown, if the session has it
    const didgeridoo::DidgeridooBody* body() const;
    // the bore the steps start from: the one asked for while it is held, else the didgeridoo's
    didgeridoo::BoreDesign base() const;
    // `design` asked to be held, shown dimmed meanwhile
    void ask(const didgeridoo::BoreDesign& design);
    // its wall and tree changed at once (its bore unchanged)
    void set_wall(didgeridoo::BoreWall wall, std::uint64_t tree);
    // the values shown: `design`, dimmed while it is being held
    void show_design(const didgeridoo::BoreDesign& design, bool dim);

    ChoiceStepper length_, mouth_, end_, flare_, wall_, tree_;
    didgeridoo::BoreHolder holder_;
    SolverWorker<didgeridoo::BoreDesign, didgeridoo::HeldBore> worker_;
    std::optional<didgeridoo::BoreDesign> asked_; // being held
};
} // namespace grms::ui
