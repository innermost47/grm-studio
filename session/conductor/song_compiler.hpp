// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The piece as each instrument plays it (GRM Hand Pan's ArrangementCompiler, for every instrument of the session): the
// conductor's sections one after the other from the piece's start, each as many times as it repeats, each time in the
// variant its order says (each repeat where it lies: repeats); in each, every instrument's part looped from the
// section's start and cut at its end (a finger it still holds lifted there), or nothing when it rests. All of an
// instrument's gestures in one part, played once; looped, the sections selected (or the whole piece) from the piece's
// start, over and over. Solved off the audio thread.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <span>
#include <vector>

#include "models/compiled_part.hpp"
#include "models/conductor.hpp"
#include "models/now_playing.hpp"
#include "models/part_schedule.hpp"
#include "models/repeat_span.hpp"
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

    // every repeat of every section in the order the piece plays them (Anthony, 16/12/2026: the piece's concrete
    // order, its variants, read at a glance)
    static std::vector<RepeatSpan> repeats(const Conductor& conductor)
    {
        std::vector<RepeatSpan> repeats;
        double start = 0.0;
        for (std::size_t s = 0; s < conductor.sections.size(); ++s)
        {
            const Section& section = conductor.sections[s];
            for (int r = 0; r < std::max(1, section.repeats); ++r)
            {
                repeats.push_back({static_cast<int>(s), r, section.variant_at(r), start, section.once_beats()});
                start += section.once_beats();
            }
        }
        return repeats;
    }

    // the repeat playing at the place `place` of the piece (an index in `repeats`), -1 before it or after its end
    static int repeat_at(const std::vector<RepeatSpan>& repeats, double place)
    {
        for (std::size_t i = 0; i < repeats.size(); ++i)
            if (place >= repeats[i].start && place < repeats[i].start + repeats[i].length)
                return static_cast<int>(i);
        return -1;
    }

    // what the piece plays at the clock's beat `beat`: its repeats, the place, the repeat there while `playing`
    static NowPlaying now(const Conductor& conductor, double beat, bool playing)
    {
        NowPlaying shown{repeats(conductor), song_place(conductor, spans(conductor), beat), -1};
        shown.at = playing ? repeat_at(shown.repeats, shown.place) : -1;
        return shown;
    }

    // the song's beat at which the clock plays the place `place` of the piece (from the loop's first section when it
    // loops); -1 when that place is not played
    static double song_beat(const Conductor& conductor, const std::vector<SectionSpan>& spans, double place)
    {
        int first = 0, last = -1;
        played_range(conductor, first, last);
        if (last < first || last >= static_cast<int>(spans.size()))
            return -1.0;
        const double start = spans[static_cast<std::size_t>(first)].start;
        const double end = spans[static_cast<std::size_t>(last)].start + spans[static_cast<std::size_t>(last)].length;
        if (place < start || place >= end)
            return -1.0;
        return conductor.loop ? place - start : place;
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
        const double length =
            each_stretch(conductor, parts.size(), [&](std::size_t instrument, int p, double start, double once) {
                if (p < static_cast<int>(parts[instrument].size()))
                    lay(parts[instrument][static_cast<std::size_t>(p)], start, once, songs[instrument].gestures);
            });
        for (CompiledPart& song : songs)
        {
            song.loop = conductor.loop;
            song.length_beats = length;
        }
        return songs;
    }

    // the piece for each instrument whose parts are read along the clock (models/part_schedule.hpp), instrument i
    // having `counts[i]` parts: the stretches compile lays its parts on
    static std::vector<PartSchedule> schedules(const Conductor& conductor, std::span<const int> counts)
    {
        std::vector<PartSchedule> songs(counts.size());
        const double length =
            each_stretch(conductor, counts.size(), [&](std::size_t instrument, int p, double start, double once) {
                if (p < counts[instrument])
                    songs[instrument].parts.push_back({start, start + once, p});
            });
        for (PartSchedule& song : songs)
        {
            song.loop = conductor.loop;
            song.length_beats = length;
        }
        return songs;
    }

    // section `section` of `conductor` played once in its variant `variant`, for each instrument (as compile lays it):
    // what a card composed plays, its rehearsal and the notes the roll shows of the others
    static std::vector<CompiledPart> section_once(const Conductor& conductor, int section, int variant,
                                                  std::span<const std::vector<CompiledPart>> parts)
    {
        if (section < 0 || section >= static_cast<int>(conductor.sections.size()))
            return std::vector<CompiledPart>(parts.size());
        Conductor once;
        once.sections = {conductor.sections[static_cast<std::size_t>(section)]};
        once.sections[0].repeats = 1;
        once.sections[0].order = {variant};
        return compile(once, parts);
    }

private:
    // every stretch the piece plays (the sections selected when it loops, from its first one): visit(instrument, part,
    // start, once) for each instrument playing a part in each repeat of each section, in the song's beats; the song's
    // length (0 without sections)
    template <class Visit>
    static double each_stretch(const Conductor& conductor, std::size_t instruments, Visit visit)
    {
        const std::vector<SectionSpan> places = spans(conductor);
        int first = 0, last = -1;
        played_range(conductor, first, last);
        if (last < first)
            return 0.0;
        const double origin = places[static_cast<std::size_t>(first)].start; // the loop starts with its first section
        for (int i = first; i <= last; ++i)
        {
            const Section& section = conductor.sections[static_cast<std::size_t>(i)];
            const double once = section.once_beats();
            for (std::size_t instrument = 0; instrument < instruments; ++instrument)
                for (int r = 0; r < std::max(1, section.repeats); ++r)
                {
                    const int p = section.part_of(instrument, section.variant_at(r));
                    if (p >= 0)
                        visit(instrument, p, places[static_cast<std::size_t>(i)].start - origin + r * once, once);
                }
        }
        return places[static_cast<std::size_t>(last)].start + places[static_cast<std::size_t>(last)].length - origin;
    }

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
