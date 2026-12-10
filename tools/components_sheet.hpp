// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The design system's components on one page, for Anthony to look at: knobs in a panel, buttons, icon buttons,
// switches, a list, a level meter caught after a loud passage, and a modal. Rendered by
// tools/render_design_system.cpp, checked by its test.
#pragma once

#include <array>
#include <memory>

#include <juce_gui_basics/juce_gui_basics.h>

#include "app/style/studio_look_and_feel.hpp"
#include "app/style/typefaces.hpp"
#include "app/widgets/icon_button.hpp"
#include "app/widgets/knob.hpp"
#include "app/widgets/modal.hpp"
#include "app/widgets/panel.hpp"
#include "app/widgets/peak_meter.hpp"
#include "constants/ui/colours.hpp"
#include "constants/ui/sizes.hpp"
#include "constants/ui/typography.hpp"

namespace grms::tools
{
class ComponentsSheet : public juce::Component
{
public:
    static constexpr int WIDTH = 1180, HEIGHT = 380, MARGIN = 40, MODAL_CONTENT_HEIGHT = 96;

    ComponentsSheet()
        : instrument_("Hand pan - D Kurd"), modal_("Export the arrangement", modal_content_, MODAL_CONTENT_HEIGHT)
    {
        setLookAndFeel(&look_);

        const char* captions[] = {"Strike", "Sympathy", "Detune", "Width"};
        const double values[] = {0.62, 0.35, 0.8, 0.5};
        for (std::size_t i = 0; i < knobs_.size(); ++i)
        {
            knobs_[i] = std::make_unique<ui::Knob>(captions[i]);
            knobs_[i]->slider().setRange(0.0, 1.0);
            knobs_[i]->slider().setValue(values[i], juce::dontSendNotification);
            instrument_.addAndMakeVisible(*knobs_[i]);
        }
        knobs_[3]->setEnabled(false);
        addAndMakeVisible(instrument_);

        play_.setButtonText("Play");
        play_.setToggleState(true, juce::dontSendNotification);
        stop_.setButtonText("Stop");
        export_.setButtonText("Export");
        export_.setEnabled(false);
        for (auto* button : {&play_, &stop_, &export_})
            addAndMakeVisible(*button);

        const std::array<std::pair<const char*, ui::Icon>, 8> icons{{
            {"Play", ui::Icon::play},
            {"Stop", ui::Icon::stop},
            {"Record", ui::Icon::record},
            {"Loop", ui::Icon::loop},
            {"Metronome", ui::Icon::metronome},
            {"Open", ui::Icon::open},
            {"Save", ui::Icon::save},
            {"Settings", ui::Icon::settings},
        }};
        for (std::size_t i = 0; i < icons.size(); ++i)
        {
            icon_buttons_[i] = std::make_unique<ui::IconButton>(icons[i].first, icons[i].second);
            addAndMakeVisible(*icon_buttons_[i]);
        }
        icon_buttons_[0]->setToggleState(true, juce::dontSendNotification);
        icon_buttons_[3]->setToggleState(true, juce::dontSendNotification);

        link_.setButtonText("Ableton Link");
        link_.setToggleState(true, juce::dontSendNotification);
        metronome_.setButtonText("Metronome");
        addAndMakeVisible(link_);
        addAndMakeVisible(metronome_);

        room_.addItemList({"Studio, 8 m", "Rehearsal room", "Concert hall"}, 1);
        room_.setSelectedId(1, juce::dontSendNotification);
        addAndMakeVisible(room_);

        // a loud passage, then a quieter one: the bars fell, the marks hold, the right channel clipped
        meter_.feed({0.5f, 1.0f}, 0.0);
        meter_.feed({0.12f, 0.2f}, 0.6);
        addAndMakeVisible(meter_);

        modal_text_.setText("The arrangement is rendered offline through the listener's head, in the room as it is "
                            "set.",
                            juce::dontSendNotification);
        modal_text_.setJustificationType(juce::Justification::topLeft);
        modal_text_.setFont(ui::Typefaces::get().body(ui::typography::BODY));
        modal_go_.setButtonText("Export");
        modal_go_.setToggleState(true, juce::dontSendNotification);
        modal_content_.addAndMakeVisible(modal_text_);
        modal_content_.addAndMakeVisible(modal_go_);
        addAndMakeVisible(modal_);

        setSize(WIDTH, HEIGHT);
    }

    ~ComponentsSheet() override { setLookAndFeel(nullptr); }

    void paint(juce::Graphics& g) override { g.fillAll(juce::Colour(ui::colours::WINDOW)); }

    void resized() override
    {
        using namespace ui;
        const auto knob = Knob::preferred_size();
        instrument_.setBounds(MARGIN, MARGIN, 4 * knob.getWidth() + 2 * spacing::LG,
                              dimensions::PANEL_TITLE + knob.getHeight() + 2 * spacing::LG);
        auto knobs = instrument_.content().withTrimmedTop(spacing::SM);
        for (auto& k : knobs_)
            k->setBounds(knobs.removeFromLeft(knob.getWidth()).withHeight(knob.getHeight()));

        int y = instrument_.getBottom() + spacing::XXL;
        int x = MARGIN;
        for (auto* button : {&play_, &stop_, &export_})
        {
            button->setBounds(x, y, 96, dimensions::BUTTON_HEIGHT);
            x += 96 + spacing::MD;
        }

        y += dimensions::BUTTON_HEIGHT + spacing::XL;
        x = MARGIN;
        for (auto& button : icon_buttons_)
        {
            button->setBounds(x, y, dimensions::ICON_BUTTON, dimensions::ICON_BUTTON);
            x += dimensions::ICON_BUTTON + spacing::SM;
        }

        y += dimensions::ICON_BUTTON + spacing::XL;
        link_.setBounds(MARGIN, y, 160, dimensions::BUTTON_HEIGHT);
        metronome_.setBounds(MARGIN + 170, y, 160, dimensions::BUTTON_HEIGHT);

        y += dimensions::BUTTON_HEIGHT + spacing::XL;
        room_.setBounds(MARGIN, y, 220, dimensions::BUTTON_HEIGHT);

        meter_.setBounds(instrument_.getRight() + spacing::XXL, MARGIN, PeakMeter::preferred_width(), 300);

        modal_.setBounds(meter_.getRight() + spacing::XXL, MARGIN, WIDTH - MARGIN - meter_.getRight() - spacing::XXL,
                         HEIGHT - 2 * MARGIN);
        auto content = modal_content_.getLocalBounds();
        modal_go_.setBounds(content.removeFromBottom(dimensions::BUTTON_HEIGHT).removeFromRight(110));
        modal_text_.setBounds(content);
    }

private:
    ui::StudioLookAndFeel look_;
    ui::Panel instrument_;
    std::array<std::unique_ptr<ui::Knob>, 4> knobs_;
    juce::TextButton play_, stop_, export_;
    std::array<std::unique_ptr<ui::IconButton>, 8> icon_buttons_;
    juce::ToggleButton link_, metronome_;
    juce::ComboBox room_;
    ui::PeakMeter meter_;
    juce::Component modal_content_;
    juce::Label modal_text_;
    juce::TextButton modal_go_;
    ui::Modal modal_;
};
} // namespace grms::tools
