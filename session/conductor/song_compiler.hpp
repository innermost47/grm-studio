// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The piece as each instrument plays it (GRM Hand Pan's ArrangementCompiler, for every instrument of the session): the
// conductor's sections one after the other from the piece's start, each as many times as it repeats, each time in the
// variant its order says; in each, every instrument's part looped from the section's start and cut at its end (a finger it still holds lifted there), or
// nothing when it rests. All of an instrument's gestures in one part, played once; looped, the sections selected (or
// the whole piece) from the piece's start, over and over. Solved off the audio thread.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <span>
#include <vector>

#include "models/compiled_part.hpp"
#include "models/conductor.hpp"
#include "models/section_span.hpp"

namespace grms
{
class SongCompiler
{
public:
    // where each section lies in the piece
    static std::vector<SectionSpan> spans(const Conductor& conductor)
    {
        std::vector<SectionSpan> spans;
        double start = 0.0;
        for (const Section& section : conductor.sections)
        {
            spans.push_back({start, section.length_beats()});
            start += spans.back().length;
        }
        return spans;
    }

    // the sections played: the selection when it loops and there is one, else every section (first, last inclusive)
    static void played_range(const Conductor& conductor, int& first, int& last)
    {
        const int count = static_cast<int>(conductor.sections.size());
        const bool selection = conductor.selected_first >= 0 && conductor.selected_last >= conductor.selected_first &&
                               conductor.selected_last < count;
        first = conductor.loop && selection ? conductor.selected_first : 0;
        last = conductor.loop && selection ? conductor.selected_last : count - 1;
    }

    // the place in the piece (quarter notes) heard at the song's beat `beat`: itself, or within the loop
    static double song_place(const Conductor& conductor, const std::vector<SectionSpan>& spans, double beat)
    {
        if (!conductor.loop || spans.empty())
            return beat;
        int first = 0, last = 0;
        played_range(conductor, first, last);
        if (last < first)
            return beat;
        const double start = spans[static_cast<std::size_t>(first)].start;
        const double length =
            spans[static_cast<std::size_t>(last)].start + spans[static_cast<std::size_t>(last)].length - start;
        return length > 0.0 ? start + std::fmod(std::max(0.0, beat), length) : beat;
    }

    // the song's beat at which section `section` starts, as the clock plays the piece (from the loop's first section
    // when it loops); -1 when it is not played
    static double section_beat(const Conductor& conductor, const std::vector<SectionSpan>& spans, int section)
    {
        int first = 0, last = -1;
        played_range(conductor, first, last);
        if (section < first || section > last || section >= static_cast<int>(spans.size()))
            return -1.0;
        const double origin = conductor.loop ? spans[static_cast<std::size_t>(first)].start : 0.0;
        return spans[static_cast<std::size_t>(section)].start - origin;
    }

    // the section playing at the place `place` of the piece, -1 before it or after its end
    static int section_at(const std::vector<SectionSpan>& spans, double place)
    {
        for (std::size_t i = 0; i < spans.size(); ++i)
            if (place >= spans[i].start && place < spans[i].start + spans[i].length)
                return static_cast<int>(i);
        return -1;
    }

    // where instrument `instrument` is in part `part` (`part_length` quarter notes long) at the place `place` of the
    // piece, as compile lays it (from the section's start, again at each repeat, in the variant that repeat plays);
    // -1 when it rests there or plays another part
    static double part_beat(const Conductor& conductor, const std::vector<SectionSpan>& spans, double place,
                            std::size_t instrument, int part, double part_length)
    {
        const int at = section_at(spans, place);
        if (at < 0 || part < 0 || part_length <= 0.0)
            return -1.0;
        const Section& section = conductor.sections[static_cast<std::size_t>(at)];
        const double in_section = place - spans[static_cast<std::size_t>(at)].start;
        const auto repeat = static_cast<int>(std::floor(in_section / section.once_beats()));
        if (section.part_of(instrument, section.variant_at(repeat)) != part)
            return -1.0;
        return std::fmod(std::fmod(in_section, section.once_beats()), part_length);
    }

    // the piece for each instrument, `parts[i]` instrument i's parts compiled each once, their lifts left where their
    // fingers' lengths end (instruments/handpan/pattern_compiler.hpp, not looped)
    static std::vector<CompiledPart> compile(const Conductor& conductor,
                                             std::span<const std::vector<CompiledPart>> parts)
    {
        std::vector<CompiledPart> songs(parts.size());
        const std::vector<SectionSpan> places = spans(conductor);
        int first = 0, last = -1;
        played_range(conductor, first, last);
        for (CompiledPart& song : songs)
            song.loop = conductor.loop;
        if (last < first)
            return songs;
        const double origin = places[static_cast<std::size_t>(first)].start; // the loop starts with its first section
        for (int i = first; i <= last; ++i)
        {
            const Section& section = conductor.sections[static_cast<std::size_t>(i)];
            const double once = section.once_beats();
            for (std::size_t instrument = 0; instrument < parts.size(); ++instrument)
                for (int r = 0; r < std::max(1, section.repeats); ++r)
                {
                    const int p = section.part_of(instrument, section.variant_at(r));
                    if (p < 0 || p >= static_cast<int>(parts[instrument].size()))
                        continue;
                    lay(parts[instrument][static_cast<std::size_t>(p)],
                        places[static_cast<std::size_t>(i)].start - origin + r * once, once,
                        songs[instrument].gestures);
                }
        }
        for (CompiledPart& song : songs)
            song.length_beats = places[static_cast<std::size_t>(last)].start +
                                places[static_cast<std::size_t>(last)].length - origin;
        return songs;
    }

private:
    // `part` looped over `once` quarter notes from `start`: what falls past the end is cut, a lift past it moved to it
    static void lay(const CompiledPart& part, double start, double once, std::vector<PartGesture>& out)
    {
        if (part.length_beats <= 0.0)
            return;
        for (double copy = 0.0; copy < once; copy += part.length_beats)
            for (PartGesture g : part.gestures)
            {
                const double beat = copy + g.beat;
                if (g.gesture.kind == TouchKind::lift)
                    g.beat = start + std::min(beat, once);
                else if (beat < once)
                    g.beat = start + beat;
                else
                    continue;
                out.push_back(g);
            }
    }
};
} // namespace grms
