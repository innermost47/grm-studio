// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Which hand plays each hit of a part, as its player plays it (Anthony, 10/12/2026: the hands are the player's to
// choose when played, not the part's). The player is rehearsed off the audio thread by the same rules as on it
// (instruments/handpan/handpan_player.hpp: its side's hand, the middle in turn, the finger's time, the arm's travel),
// on hand pans nobody hears: each of the player's hand pans with what it plays (a section of the piece, every hand pan
// of the player in it, as the song compiler lays it: what the audio thread plays; or one part alone), looped
// parts::REHEARSAL_PASSES times at the session's tempo; the last pass is told, as a loop plays it. A hit no hand can
// play is refused (a hand busy on the other hand pan included, or one the player's stand holds elsewhere): the roll
// shows it, the instrument saying no. Each
// gesture lands on the sample the transport plays it at (session/parts/part_playback.hpp).
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

#include "constants/parts.hpp"
#include "constants/transport.hpp"
#include "instruments/handpan/handpan_player.hpp"
#include "instruments/handpan/pattern_compiler.hpp"
#include "instruments/handpan/silent_pans.hpp"
#include "models/handpan/pattern.hpp"
#include "models/handpan/rehearsed_gesture.hpp"
#include "models/handpan/rehearsed_pan.hpp"
#include "models/handpan/sound_model.hpp"
#include "models/player_hands.hpp"
#include "models/player_reach.hpp"

namespace grms::handpan
{
class PartRehearsal
{
public:
    // the hand that strikes each of the `hits` hits of the part hand pan `told` plays (by index in its pattern), its
    // player playing every hand pan of `pans`; none when it is refused (in any of its loops of the last pass) or not
    // played (a field the hand pan does not have, a step past the end), at `tempo` BPM
    static std::vector<std::optional<Hand>> hands(std::span<const RehearsedPan> pans, std::size_t told,
                                                  std::size_t hits, const PlayerHands& player, double tempo)
    {
        std::vector<std::optional<Hand>> hand(hits);
        double length = 0.0, rate = 0.0;
        std::vector<const SoundModel*> sounds;
        PlayerReach reach;
        bool travels = false;
        for (const RehearsedPan& pan : pans)
        {
            length = std::max(length, pan.song.length_beats);
            if (pan.sound == nullptr)
                return hand;
            rate = pan.sound->sample_rate;
            sounds.push_back(pan.sound);
            reach.instruments.push_back(pan.targets);
            travels = travels || !pan.targets.empty();
        }
        if (told >= pans.size() || length <= 0.0 || tempo <= 0.0 || rate <= 0.0)
            return hand;

        const double samples_per_beat = rate * transport::SECONDS_PER_MINUTE / tempo;
        std::vector<RehearsedGesture> rehearsed;
        for (int pass = 0; pass < parts::REHEARSAL_PASSES; ++pass)
            for (std::size_t p = 0; p < pans.size(); ++p)
                for (const PartGesture& g : pans[p].song.gestures)
                {
                    const double beat = pass * length + g.beat + g.offset * tempo / transport::SECONDS_PER_MINUTE;
                    rehearsed.push_back({static_cast<std::int64_t>(std::floor(beat * samples_per_beat)), pass, p, &g});
                }
        std::stable_sort(rehearsed.begin(), rehearsed.end(),
                         [](const RehearsedGesture& a, const RehearsedGesture& b) { return a.sample < b.sample; });

        SilentPans silent(sounds);
        const PlayerReach* aimed = travels ? &reach : nullptr;
        HandpanPlayer hands;
        for (std::size_t p = 0; p < pans.size(); ++p)
            hands.set_limbs(p, pans[p].limbs);
        std::vector<bool> refused(hits, false);
        for (const RehearsedGesture& r : rehearsed)
        {
            for (std::optional<std::int64_t> due = hands.next_due(); due && *due <= r.sample; due = hands.next_due())
                hands.run_due(silent, player, aimed, *due);
            const bool taken = hands.play(r.gesture->gesture, r.pan, silent, player, aimed, r.sample);
            const int hit = r.gesture->hit;
            if (r.pass != parts::REHEARSAL_PASSES - 1 || r.pan != told || r.gesture->gesture.kind == TouchKind::lift ||
                hit < 0 || hit >= static_cast<int>(hits))
                continue;
            const auto h = static_cast<std::size_t>(hit);
            refused[h] = refused[h] || !taken;
            hand[h] = refused[h] ? std::nullopt : hands.taken();
        }
        return hand;
    }

    // the hand that strikes each hit of `pattern` (by index) played alone, looped, on the hand pan of model `sound`
    // (its notes, the ding first, and where each field lies) whose fields stand at `targets` in the room (empty: no
    // travel), with the hands `limbs` of its player
    static std::vector<std::optional<Hand>> hands(const Pattern& pattern, const SoundModel& sound,
                                                  const PlayerHands& player, const std::vector<TouchTarget>& targets,
                                                  LimbSet limbs, double tempo)
    {
        std::vector<int> notes;
        for (int f = 0; f < sound.field_count; ++f)
            notes.push_back(sound.fields[static_cast<std::size_t>(f)].note);
        const RehearsedPan alone{
            &sound, targets, {PatternCompiler::compile(pattern, notes, 0), pattern.length_beats()}, limbs};
        return hands(std::span<const RehearsedPan>(&alone, 1), 0, pattern.hits.size(), player, tempo);
    }
};
} // namespace grms::handpan
