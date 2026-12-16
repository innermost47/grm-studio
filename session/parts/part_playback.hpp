// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// One instrument's part played along the song, on the audio thread (GRM Hand Pan's PatternSequencer and BlockStrikes):
// the part looped from the song's start (or played once from it: a piece), each gesture of a block at its sample, floor((beat - start) / beats per
// sample), in the part's order (the graph orders them by sample, stably). A flam's grace before the part's first beat is
// played at the end of the loop before. A finger the part holds (a muted note's, a harmonic's) is lifted when the
// transport stops or pauses, when the clock jumps, and when the part changes: none stays laid, its hand held, with no lift to come.
// Nothing allocated.
#pragma once

#include <algorithm>
#include <bitset>
#include <cmath>
#include <cstddef>

#include "constants/midi.hpp"
#include "constants/transport.hpp"
#include "models/clock_block.hpp"
#include "models/compiled_part.hpp"
#include "models/gesture.hpp"

namespace grms
{
class PartPlayback
{
public:
    // the instrument of the session the part plays
    explicit PartPlayback(std::size_t instrument = 0) : instrument_(instrument) {}

    const CompiledPart* part() const { return part_; }

    // `part` from now on (it outlives its use here; null: none): what the one before held is lifted first,
    // emit(sample, gesture) at sample 0
    template <class Emit>
    void set(const CompiledPart* part, Emit emit)
    {
        release(emit);
        part_ = part;
    }

    // the gestures of `block` (of `samples` samples): emit(sample, gesture); stopped or paused, or the clock moved
    // elsewhere, the fingers held lifted (their lifts are not where it goes)
    template <class Emit>
    void gather(const ClockBlock& block, int samples, Emit emit)
    {
        if (block.jumped)
            release(emit);
        if (!block.playing || block.beats_per_sample <= 0.0 || samples <= 0)
        {
            release(emit);
            return;
        }
        if (part_ == nullptr)
            return;
        const double end = block.start_beat + block.beats_per_sample * samples;
        gestures_in(*part_, block.start_beat, end, block.tempo, [&](double beat, const Gesture& gesture) {
            const int at = static_cast<int>(std::floor((beat - block.start_beat) / block.beats_per_sample));
            hold(gesture);
            emit(std::clamp(at, 0, samples - 1), gesture);
        });
    }

    // every gesture of `part` in [from, to) of the song (quarter notes, the part starting at 0), at `tempo` BPM:
    // emit(beat, gesture), in the part's order
    template <class Emit>
    static void gestures_in(const CompiledPart& part, double from, double to, double tempo, Emit emit)
    {
        const double length = part.length_beats;
        if (length <= 0.0 || tempo <= 0.0 || to <= from)
            return;
        for (const PartGesture& g : part.gestures)
        {
            const double at = g.beat + g.offset * tempo / transport::SECONDS_PER_MINUTE;
            if (!part.loop)
            {
                if (at >= from && at < to)
                    emit(at, g.gesture);
                continue;
            }
            for (double k = std::ceil((from - at) / length); at + k * length < to; k += 1.0)
                emit(at + k * length, g.gesture);
        }
    }

private:
    // the notes the part holds a finger on
    void hold(const Gesture& gesture)
    {
        if (gesture.note < 0 || gesture.note >= midi::NOTES)
            return;
        const auto note = static_cast<std::size_t>(gesture.note);
        if (gesture.kind == TouchKind::lift)
            held_.reset(note);
        else if (gesture.kind == TouchKind::strike && gesture.held)
            held_.set(note);
    }

    // every finger held lifted, at sample 0
    template <class Emit>
    void release(Emit emit)
    {
        if (held_.none())
            return;
        for (std::size_t note = 0; note < held_.size(); ++note)
            if (held_.test(note))
            {
                Gesture lift;
                lift.instrument = instrument_;
                lift.note = static_cast<int>(note);
                lift.kind = TouchKind::lift;
                emit(0, lift);
            }
        held_.reset();
    }

    std::size_t instrument_;
    const CompiledPart* part_ = nullptr;
    std::bitset<midi::NOTES> held_; // by MIDI note
};
} // namespace grms
