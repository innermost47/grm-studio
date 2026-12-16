// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/widgets/transport_bar.hpp"

#include <cmath>

#include "app/style/typefaces.hpp"
#include "constants/transport.hpp"
#include "constants/ui/colours.hpp"
#include "constants/ui/sizes.hpp"
#include "constants/ui/typography.hpp"
#include "session/conductor/conductor_editor.hpp"
#include "session/conductor/song_compiler.hpp"

namespace grms::ui
{
TransportBar::TransportBar(StudioAudio& audio)
    : audio_(audio), play_("Play", Icon::play), pause_("Pause", Icon::pause), stop_("Stop", Icon::stop),
      loop_("Loop the sections selected", Icon::loop), tempo_("TEMPO"),
      frames_(this, [this](double seconds) { advance(seconds); })
{
    play_.onClick = [this] {
        if (StudioSession* session = audio_.session())
            session->transport().play();
    };
    pause_.onClick = [this] {
        if (StudioSession* session = audio_.session())
            session->transport().pause();
    };
    stop_.onClick = [this] {
        if (StudioSession* session = audio_.session())
            session->transport().stop();
    };
    loop_.onClick = [this] {
        if (StudioSession* session = audio_.session())
        {
            Conductor c = session->setup().project.conductor;
            ConductorEditor::set_loop(c, !c.loop);
            session->set_conductor(c);
            refresh();
            if (on_loop)
                on_loop();
        }
    };
    juce::Slider& tempo = tempo_.slider();
    tempo.setRange(transport::TEMPO_MIN, transport::TEMPO_MAX, 1.0);
    tempo.setValue(transport::TEMPO_DEFAULT, juce::dontSendNotification);
    tempo.onValueChange = [this] {
        if (StudioSession* session = audio_.session())
            session->set_tempo(tempo_.slider().getValue());
        repaint();
    };
    for (juce::Component* c : {static_cast<juce::Component*>(&play_), static_cast<juce::Component*>(&pause_),
                               static_cast<juce::Component*>(&stop_), static_cast<juce::Component*>(&loop_),
                               static_cast<juce::Component*>(&tempo_)})
        addAndMakeVisible(c);
}

void TransportBar::refresh()
{
    if (StudioSession* session = audio_.session())
    {
        tempo_.slider().setValue(session->setup().project.tempo, juce::dontSendNotification);
        loop_.setToggleState(session->setup().project.conductor.loop, juce::dontSendNotification);
    }
    repaint();
}

void TransportBar::advance(double)
{
    StudioSession* session = audio_.session();
    if (session == nullptr)
        return;
    const Transport& transport = session->transport();
    play_.setToggleState(transport.shown_playing(), juce::dontSendNotification);
    const Conductor& c = session->setup().project.conductor;
    const std::vector<SectionSpan> spans = SongCompiler::spans(c);
    const double beat = transport.shown_beat();
    const double place = SongCompiler::song_place(c, spans, beat);
    const int at = SongCompiler::section_at(spans, place);
    juce::String position = "end";
    if (at >= 0)
    {
        const Section& section = c.sections[static_cast<std::size_t>(at)];
        const double in = place - spans[static_cast<std::size_t>(at)].start;
        const double bar_beats = section.bar_beats();
        const auto bar = static_cast<int>(std::floor(in / bar_beats + 1e-9));
        const double beat_length = parts::QUARTER_NOTE / section.signature.denominator;
        const auto beat_in_bar = static_cast<int>(std::floor((in - bar * bar_beats) / beat_length + 1e-9));
        position = juce::String(section.name) + juce::String::fromUTF8("  \xc2\xb7  ") + juce::String(bar + 1) + "." +
                   juce::String(beat_in_bar + 1);
    }
    else if (c.sections.empty())
        position = "no section";
    const auto seconds = static_cast<int>(beat * transport::SECONDS_PER_MINUTE / std::max(1.0, transport.tempo()));
    const juce::String clock = juce::String(seconds / 60) + ":" + juce::String(seconds % 60).paddedLeft('0', 2);
    if (position != position_ || clock != clock_)
    {
        position_ = position;
        clock_ = clock;
        repaint();
    }
}

void TransportBar::resized()
{
    auto area = getLocalBounds().reduced(spacing::XL, spacing::MD);
    auto buttons = area.removeFromTop(dimensions::ICON_BUTTON);
    for (IconButton* b : {&play_, &pause_, &stop_, &loop_})
    {
        b->setBounds(buttons.removeFromLeft(dimensions::ICON_BUTTON));
        buttons.removeFromLeft(spacing::SM);
    }
    area.removeFromTop(spacing::LG);
    tempo_.setBounds(area.removeFromLeft(Knob::preferred_size().getWidth()).withHeight(Knob::preferred_size().getHeight()));
}

void TransportBar::paint(juce::Graphics& g)
{
    auto area = getLocalBounds().reduced(spacing::XL, spacing::MD);
    area.removeFromTop(dimensions::ICON_BUTTON + spacing::LG);
    area.removeFromLeft(Knob::preferred_size().getWidth() + spacing::MD);
    auto text = area.removeFromTop(Knob::preferred_size().getHeight());
    g.setColour(juce::Colour(colours::ACCENT));
    g.setFont(Typefaces::get().body(typography::HEADING));
    g.drawText(juce::String(static_cast<int>(std::lround(tempo_.slider().getValue()))) + " BPM",
               text.removeFromTop(text.getHeight() / 2), juce::Justification::bottomLeft);
    g.setColour(juce::Colour(colours::TEXT_DIM));
    g.setFont(Typefaces::get().body(typography::BODY));
    g.drawText(clock_, text, juce::Justification::centredLeft);
    g.setColour(juce::Colour(colours::TEXT));
    g.setFont(Typefaces::get().strong(typography::BODY));
    g.drawText(position_, area.removeFromTop(static_cast<int>(typography::HEADING) + spacing::MD),
               juce::Justification::centredLeft);
}
} // namespace grms::ui
