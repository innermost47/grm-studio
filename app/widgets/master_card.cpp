// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/widgets/master_card.hpp"

#include <algorithm>
#include <cmath>

#include "app/style/typefaces.hpp"
#include "constants/ui/colours.hpp"
#include "constants/ui/conductor.hpp"
#include "constants/ui/sizes.hpp"
#include "constants/ui/typography.hpp"
#include "session/conductor/song_compiler.hpp"

namespace grms::ui
{
namespace
{
juce::String letter(int variant) { return juce::String::charToString(static_cast<juce::juce_wchar>('A' + variant)); }

// a length of the piece told in minutes and seconds
juce::String clock(double seconds)
{
    const auto whole = static_cast<int>(std::lround(seconds));
    return juce::String(whole / 60) + ":" + juce::String(whole % 60).paddedLeft('0', 2);
}
} // namespace

MasterCard::MasterCard(StudioAudio& audio)
    : audio_(audio), frames_(this, [this](double seconds) { advance(seconds); })
{
}

void MasterCard::refresh()
{
    columns_.clear();
    names_.clear();
    instruments_.clear();
    parts_.clear();
    part_names_.clear();
    loop_first_ = loop_last_ = -1;
    if (StudioSession* session = audio_.session())
    {
        const StudioProject& project = session->setup().project;
        const Conductor& c = project.conductor;
        columns_ = SongCompiler::repeats(c);
        for (const Section& section : c.sections)
            names_.push_back(juce::String::fromUTF8(section.name.c_str()));
        for (std::size_t i = 0; i < project.instruments.size(); ++i)
        {
            const PlacedInstrument& placed = project.instruments[i];
            instruments_.push_back(juce::String::fromUTF8(placed.name.c_str()));
            std::vector<juce::String> named;
            for (int part = 0; part < PartListEditor::count(placed.body); ++part)
                named.push_back(juce::String::fromUTF8(PartListEditor::name(placed.body, part).c_str()));
            part_names_.push_back(std::move(named));
            std::vector<int> played;
            for (const RepeatSpan& column : columns_)
                played.push_back(c.sections[static_cast<std::size_t>(column.section)].part_of(i, column.variant));
            parts_.push_back(std::move(played));
        }
        int first = 0, last = -1;
        SongCompiler::played_range(c, first, last);
        if (c.loop)
            for (std::size_t k = 0; k < columns_.size(); ++k)
                if (columns_[k].section >= first && columns_[k].section <= last)
                {
                    loop_first_ = loop_first_ < 0 ? static_cast<int>(k) : loop_first_;
                    loop_last_ = static_cast<int>(k);
                }
    }
    advance(0.0);
    repaint();
}

void MasterCard::advance(double)
{
    StudioSession* session = audio_.session();
    if (session == nullptr)
        return;
    // the repeat playing found among the columns by its section and repeat: a card listened to alone plays its
    // variant once, laid otherwise than the piece
    const NowPlaying now = session->now_playing();
    double place = now.place;
    int playing = -1;
    if (const RepeatSpan* repeat = now.repeat())
        for (std::size_t k = 0; k < columns_.size(); ++k)
            if (columns_[k].section == repeat->section && columns_[k].repeat == repeat->repeat)
            {
                playing = static_cast<int>(k);
                place = columns_[k].start + now.progress() * columns_[k].length;
            }
    const double tempo = session->setup().project.tempo; // the piece's length told at the tempo it plays
    if (place == place_ && playing == playing_ && tempo == tempo_)
        return;
    place_ = place;
    playing_ = playing;
    tempo_ = tempo;
    repaint();
}

void MasterCard::set_picked(std::size_t instrument)
{
    picked_ = instrument;
    repaint();
}

double MasterCard::length() const
{
    return columns_.empty() ? 0.0 : columns_.back().start + columns_.back().length;
}

juce::Rectangle<float> MasterCard::timeline() const
{
    auto area = getLocalBounds().toFloat().reduced(spacing::MD);
    area.removeFromTop(dimensions::ICON_BUTTON + 2.0f * conductor::MASTER_RULER);
    return area.withTrimmedLeft(static_cast<float>(conductor::MASTER_LABEL));
}

float MasterCard::row_height() const
{
    const float rows = static_cast<float>(std::max<std::size_t>(1, instruments_.size()));
    return std::min(static_cast<float>(conductor::MASTER_ROW), timeline().getHeight() / rows);
}

float MasterCard::x_of(double place) const
{
    const juce::Rectangle<float> area = timeline();
    const double total = length();
    return total > 0.0 ? area.getX() + static_cast<float>(place / total) * area.getWidth() : area.getX();
}

juce::String MasterCard::tooltip_at(juce::Point<float> at) const
{
    const juce::String told = "The piece as it plays: click to place the playhead";
    const juce::Rectangle<float> area = timeline();
    const bool inside = at.x >= area.getX() && at.x < area.getRight();
    const int k = inside ? SongCompiler::repeat_at(columns_, place_at(at.x)) : -1;
    if (k < 0)
        return told;
    const RepeatSpan& column = columns_[static_cast<std::size_t>(k)];
    const auto repeats = std::count_if(columns_.begin(), columns_.end(),
                                       [&](const RepeatSpan& c) { return c.section == column.section; });
    juce::String text = names_[static_cast<std::size_t>(column.section)] + ", repeat " +
                        juce::String(column.repeat + 1) + " of " + juce::String(repeats) + ", variant " +
                        letter(column.variant);
    const float rows = row_height();
    const auto row = rows > 0.0f && at.y >= area.getY() ? static_cast<std::size_t>((at.y - area.getY()) / rows)
                                                         : instruments_.size();
    if (row < instruments_.size())
    {
        const int part = parts_[row][static_cast<std::size_t>(k)];
        text += juce::String::fromUTF8(" \xc2\xb7 ") + instruments_[row] + ": " +
                (part >= 0 && part < static_cast<int>(part_names_[row].size())
                     ? part_names_[row][static_cast<std::size_t>(part)]
                     : juce::String("rest"));
    }
    return text + ". Click to play from here";
}

double MasterCard::place_at(float x) const
{
    const juce::Rectangle<float> area = timeline();
    return area.getWidth() > 0.0f ? (x - area.getX()) / area.getWidth() * length() : 0.0;
}

void MasterCard::locate(float x)
{
    StudioSession* session = audio_.session();
    if (session == nullptr || columns_.empty())
        return;
    const Conductor played = session->played_conductor();
    const double place = std::clamp(place_at(x), 0.0, std::nextafter(length(), 0.0));
    const double beat = SongCompiler::song_beat(played, SongCompiler::spans(played), place);
    if (beat >= 0.0)
        session->transport().locate(beat);
}

void MasterCard::mouseDown(const juce::MouseEvent& e) { locate(e.position.x); }

void MasterCard::mouseDrag(const juce::MouseEvent& e) { locate(e.position.x); }

void MasterCard::paint(juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat().reduced(borders::HAIRLINE / 2.0f);
    g.setColour(juce::Colour(colours::PANEL));
    g.fillRoundedRectangle(bounds, borders::CORNER);
    g.setColour(juce::Colour(colours::LINE));
    g.drawRoundedRectangle(bounds, borders::CORNER, borders::HAIRLINE);

    auto inner = getLocalBounds().toFloat().reduced(spacing::MD);
    auto title = inner.removeFromTop(static_cast<float>(dimensions::ICON_BUTTON));
    g.setFont(Typefaces::get().heading(typography::SMALL));
    g.setColour(juce::Colour(colours::TEXT_DIM));
    g.drawText("PIECE", title, juce::Justification::centredLeft, false);
    const double beats = length();
    if (beats > 0.0 && tempo_ > 0.0)
    {
        g.setFont(Typefaces::get().body(typography::CAPTION));
        g.drawText(juce::String(columns_.size()) + (columns_.size() == 1 ? " repeat" : " repeats") +
                       juce::String::fromUTF8("  \xc2\xb7  ") + clock(beats * 60.0 / tempo_),
                   title, juce::Justification::centredRight, false);
    }
    if (columns_.empty())
    {
        g.drawText("No card yet", inner, juce::Justification::centred, false);
        return;
    }

    const juce::Rectangle<float> area = timeline();
    const float ruler = conductor::MASTER_RULER, rows = row_height();
    const float top = area.getY() - 2.0f * ruler;
    const float bottom = area.getY() + rows * static_cast<float>(instruments_.size());
    const juce::Font caption = Typefaces::get().body(typography::CAPTION);
    g.setFont(caption);
    // each card's name over its repeats, every other card shaded; each repeat's variant under it
    for (std::size_t k = 0; k < columns_.size();)
    {
        std::size_t end = k;
        while (end < columns_.size() && columns_[end].section == columns_[k].section)
            ++end;
        const float left = x_of(columns_[k].start), right = x_of(columns_[end - 1].start + columns_[end - 1].length);
        const juce::Rectangle<float> band(left, top, right - left, bottom - top);
        if (columns_[k].section % 2 == 1)
        {
            g.setColour(juce::Colour(colours::RAISED));
            g.fillRect(band);
        }
        g.setColour(juce::Colour(colours::TEXT));
        g.drawText(names_[static_cast<std::size_t>(columns_[k].section)],
                   band.withHeight(ruler).reduced(spacing::XS, 0),
                   juce::Justification::centredLeft, true);
        k = end;
    }
    for (std::size_t k = 0; k < columns_.size(); ++k)
    {
        const float left = x_of(columns_[k].start), right = x_of(columns_[k].start + columns_[k].length);
        g.setColour(juce::Colour(columns_[k].variant > 0 ? colours::ACCENT : colours::TEXT_DIM));
        g.drawText(letter(columns_[k].variant), juce::Rectangle<float>(left, top + ruler, right - left, ruler),
                   juce::Justification::centred, false);
    }
    // the loop, over the cards it plays
    if (loop_first_ >= 0)
    {
        const RepeatSpan& last = columns_[static_cast<std::size_t>(loop_last_)];
        const float left = x_of(columns_[static_cast<std::size_t>(loop_first_)].start);
        g.setColour(juce::Colour(colours::ACCENT));
        g.fillRect(juce::Rectangle<float>(left, top - borders::RING, x_of(last.start + last.length) - left,
                                          borders::RING * 2.0f));
    }
    // a row an instrument: its name, then the part it plays in each repeat
    for (std::size_t i = 0; i < instruments_.size(); ++i)
    {
        const juce::Rectangle<float> row(inner.getX(), area.getY() + rows * static_cast<float>(i), inner.getWidth(),
                                         rows);
        if (i == picked_)
        {
            g.setColour(juce::Colour(colours::ACCENT).withAlpha(conductor::ROW_TINT));
            g.fillRect(row);
        }
        g.setColour(juce::Colour(i == picked_ ? colours::ACCENT : colours::TEXT_DIM));
        g.drawText(instruments_[i], row.withWidth(static_cast<float>(conductor::MASTER_LABEL) - spacing::SM),
                   juce::Justification::centredLeft, true);
        for (std::size_t k = 0; k < columns_.size(); ++k)
        {
            const int part = parts_[i][k];
            if (part < 0 || part >= static_cast<int>(part_names_[i].size()))
                continue;
            const float left = x_of(columns_[k].start), right = x_of(columns_[k].start + columns_[k].length);
            const auto cell = juce::Rectangle<float>(left, row.getY(), right - left, rows).reduced(borders::HAIRLINE);
            const std::size_t apart = static_cast<std::size_t>(part) % colours::TEMPER_APART.size();
            const juce::Colour colour(colours::TEMPER[colours::TEMPER_APART[apart]]);
            g.setColour(colour.withAlpha(conductor::MASTER_FILL));
            g.fillRoundedRectangle(cell, borders::CORNER / 2.0f);
            g.setColour(colour);
            g.drawRoundedRectangle(cell, borders::CORNER / 2.0f, borders::HAIRLINE);
            const juce::String& name = part_names_[i][static_cast<std::size_t>(part)];
            if (juce::GlyphArrangement::getStringWidth(caption, name) + 2.0f * spacing::XS <= cell.getWidth())
            {
                g.setColour(juce::Colour(colours::TEXT));
                g.drawText(name, cell, juce::Justification::centred, false);
            }
        }
    }
    // the repeat playing, and the playhead
    if (playing_ >= 0)
    {
        const RepeatSpan& now = columns_[static_cast<std::size_t>(playing_)];
        const float left = x_of(now.start);
        g.setColour(juce::Colour(colours::TEXT).withAlpha(conductor::MASTER_PLAYING));
        g.fillRect(juce::Rectangle<float>(left, top, x_of(now.start + now.length) - left, bottom - top));
    }
    if (place_ >= 0.0 && place_ <= beats)
    {
        g.setColour(juce::Colour(playing_ >= 0 ? colours::SIGNAL : colours::TEXT_DIM));
        g.drawLine(x_of(place_), top, x_of(place_), bottom, borders::RING);
    }
}
} // namespace grms::ui
