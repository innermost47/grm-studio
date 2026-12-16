// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The song's clock (session/transport.hpp) and a part played along it (session/parts/part_playback.hpp), against GRM
// Hand Pan v0.2.3 bit for bit: the clock played, paused, stopped and its tempo changed over blocks of every size; the
// strikes of grooves drawn at random, each at its sample of each block, in the same order (v0.2.3's BlockStrikes). A
// finger the part holds is lifted when the transport stops or pauses, when the clock is moved, and when the part changes.
#include <algorithm>
#include <cstddef>
#include <iterator>
#include <random>
#include <utility>
#include <vector>

#include "grm_hand_pan/core/block_strikes.hpp"
#include "grm_hand_pan/core/pattern_compiler.hpp"
#include "grm_hand_pan/core/transport.hpp"
#include "constants/handpan/scales.hpp"
#include "instruments/handpan/pattern_compiler.hpp"
#include "models/compiled_part.hpp"
#include "models/handpan/pattern.hpp"
#include "session/parts/part_playback.hpp"
#include "session/transport.hpp"
#include "support/identical.hpp"
#include "support/test_report.hpp"

using namespace grms;

namespace
{
constexpr double RATE = 48000.0;
constexpr int BLOCKS = 3000;
constexpr int SIZES[] = {128, 37, 512, 1, 1024, 64};
const std::vector<int> KURD(handpan::D_KURD.begin(), handpan::D_KURD.end());

int size_of(int block) { return SIZES[static_cast<std::size_t>(block) % std::size(SIZES)]; }

// what the clock is asked before `block`, on both clocks
template <class Clock>
void ask(Clock& clock, int block)
{
    if (block == 0 || block == 900)
        clock.play();
    if (block == 600)
        clock.pause();
    if (block == 1500)
        clock.stop();
    if (block == 1600)
        clock.play();
}

double tempo_at(int block) { return block < 1200 ? 97.3 : 161.0; }

// a groove drawn at random, for both compilers
std::pair<handpan::Pattern, grmh::Pattern> groove(std::mt19937& random)
{
    handpan::Pattern studio;
    grmh::Pattern reference;
    studio.bars = reference.bars = 2;
    std::uniform_int_distribution<int> step(0, studio.step_count() - 1), field(0, handpan::SCALE_NOTES - 1),
        kind(0, 3), flam(0, 4);
    std::uniform_real_distribution<double> unit(0.0, 1.0), centred(-1.0, 1.0);
    for (int h = 0; h < 40; ++h)
    {
        handpan::PatternHit hit;
        hit.step = step(random);
        hit.field = field(random);
        hit.x = centred(random);
        hit.y = centred(random);
        hit.kind = static_cast<handpan::HitKind>(kind(random));
        const int copies = flam(random) == 0 ? 2 : 1;
        for (int c = 0; c < copies; ++c)
        {
            hit.size = unit(random);
            studio.hits.push_back(hit);
            reference.hits.push_back({hit.step, hit.field, hit.x, hit.y, hit.size, grmh::HandChoice::automatic,
                                      static_cast<grmh::HitKind>(hit.kind)});
        }
    }
    return {studio, reference};
}

struct Struck
{
    int sample, note, velocity;
};
} // namespace

int main()
{
    test::TestReport report("transport");

    // ---- the clock
    {
        Transport studio;
        grmh::Transport reference;
        test::Identical beat, rate, playing, tempo;
        for (int b = 0; b < BLOCKS; ++b)
        {
            ask(studio, b);
            ask(reference, b);
            studio.set_tempo(tempo_at(b));
            const ClockBlock s = studio.advance(RATE, size_of(b));
            const grmh::ClockBlock r = reference.advance(grmh::HostPosition{}, tempo_at(b), RATE, size_of(b));
            beat.compare(s.start_beat, r.start_beat);
            rate.compare(s.beats_per_sample, r.beats_per_sample);
            playing.compare(s.playing ? 1 : 0, r.playing ? 1 : 0);
            tempo.compare(s.tempo, r.tempo);
        }
        beat.expect(report, "each block's beat = v0.2.3's: played, paused, stopped, played again");
        rate.expect(report, "its beats per sample = v0.2.3's, the tempo changed");
        playing.expect(report, "playing or not = v0.2.3's");
        tempo.expect(report, "its tempo = v0.2.3's");
        studio.set_tempo(1000.0);
        const double fast = studio.tempo();
        studio.set_tempo(1.0);
        report.expect(fast == transport::TEMPO_MAX && studio.tempo() == transport::TEMPO_MIN,
                      "a tempo held between 30 and 240 BPM");
    }

    // ---- the strikes of a part at their samples
    std::mt19937 random(11);
    test::Identical sample, note, velocity;
    bool counts = true;
    for (int g = 0; g < 6; ++g)
    {
        const auto [pattern, reference_pattern] = groove(random);
        const CompiledPart part{handpan::PatternCompiler::compile(pattern, KURD, 0), pattern.length_beats()};
        const std::vector<grmh::ScheduledStrike> reference_strikes =
            grmh::PatternCompiler::compile(reference_pattern, KURD, grmh::PlayerHands{});
        grmh::PatternSequencer sequencer;
        sequencer.set(&reference_strikes, reference_pattern.length_beats());

        Transport clock;
        grmh::Transport reference_clock;
        PartPlayback playback;
        playback.set(&part, [](int, const Gesture&) {});
        grmh::BlockStrikes reference_block;
        for (int b = 0; b < BLOCKS; ++b)
        {
            ask(clock, b);
            ask(reference_clock, b);
            clock.set_tempo(tempo_at(b));
            const int n = size_of(b);
            const ClockBlock block = clock.advance(RATE, n);
            std::vector<Struck> studio;
            playback.gather(block, n, [&](int at, const Gesture& gesture) {
                if (gesture.kind == TouchKind::strike)
                    studio.push_back({at, gesture.note, gesture.velocity});
            });
            std::stable_sort(studio.begin(), studio.end(),
                             [](const Struck& a, const Struck& b2) { return a.sample < b2.sample; });
            reference_block.gather(sequencer, reference_clock.advance(grmh::HostPosition{}, tempo_at(b), RATE, n), n);
            std::vector<Struck> reference;
            for (int i = 0; i < reference_block.size(); ++i)
                if (reference_block[i].kind == grmh::TouchKind::strike)
                    reference.push_back({reference_block[i].sample, reference_block[i].note, reference_block[i].velocity});
            counts = counts && studio.size() == reference.size();
            for (std::size_t i = 0; i < std::min(studio.size(), reference.size()); ++i)
            {
                sample.compare(studio[i].sample, reference[i].sample);
                note.compare(studio[i].note, reference[i].note);
                velocity.compare(studio[i].velocity, reference[i].velocity);
            }
        }
    }
    report.expect(counts, "as many strikes in each block as v0.2.3");
    sample.expect(report, "each strike at v0.2.3's sample of its block (graces of flams included)");
    note.expect(report, "in v0.2.3's order: its note");
    velocity.expect(report, "and its velocity");

    // ---- a finger held when the transport stops, pauses, or the part changes
    handpan::Pattern muted;
    muted.hits = {{0, 2, 0.0, 0.0, 0.5, HandChoice::automatic, handpan::HitKind::muted, 8}};
    const CompiledPart held{handpan::PatternCompiler::compile(muted, KURD, 3), muted.length_beats()};
    const auto lifted_on = [&](auto&& end) {
        Transport clock;
        PartPlayback playback(3);
        playback.set(&held, [](int, const Gesture&) {});
        clock.play();
        std::vector<Gesture> heard;
        const auto keep = [&](int, const Gesture& gesture) { heard.push_back(gesture); };
        playback.gather(clock.advance(RATE, 128), 128, keep);
        heard.clear();
        end(clock, playback, keep);
        return heard.size() == 1 && heard[0].kind == TouchKind::lift && heard[0].note == KURD[2] &&
               heard[0].instrument == 3 && heard[0].offset == 0;
    };
    report.expect(lifted_on([](Transport& clock, PartPlayback& playback, const auto& keep) {
                      clock.stop();
                      playback.gather(clock.advance(RATE, 128), 128, keep);
                  }) &&
                      lifted_on([](Transport& clock, PartPlayback& playback, const auto& keep) {
                          clock.pause();
                          playback.gather(clock.advance(RATE, 128), 128, keep);
                      }) &&
                      lifted_on([](Transport&, PartPlayback& playback, const auto& keep) { playback.set(nullptr, keep); }),
                  "a muted note's finger lifted when the transport stops, pauses, or the part changes");
    double located = -1.0;
    report.expect(lifted_on([&](Transport& clock, PartPlayback& playback, const auto& keep) {
                      clock.locate(5.0); // between the strike (beat 0) and its lift (beat 2) of the next loop
                      const ClockBlock block = clock.advance(RATE, 128);
                      located = block.playing && block.jumped ? block.start_beat : -1.0;
                      playback.gather(block, 128, keep);
                  }) && located == 5.0,
                  "the clock moved to a beat, still playing: there at the next block, the finger held lifted");
    return report.finish();
}
