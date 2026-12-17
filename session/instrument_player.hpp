// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A player in the audio graph (session/audio_graph.hpp): the one who plays one instrument or several
// (session/instrument_voice.hpp), with their limits (a hand pan player: two hands, the time of a finger, the travel of
// an arm). Gestures reach the instruments through them; one they cannot play is counted. What their hands did, and what
// they refused, is told to the interface through a queue (models/played_touch.hpp). The graph stops at the sample one
// of their fingers waits for. Who they are, where each instrument stands for them and the limbs their stand leaves each
// come from the message thread (none of it by default), with the song of each instrument whose parts are read along the
// clock (models/part_schedule.hpp); the graph tells it where the song's clock is at each block. A player made of
// several, one per kind of instrument (session/players/stand_performer.hpp), has the touches of each told through it,
// in the order they were played. On the audio thread it never allocates, locks or solves.
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

#include "constants/session.hpp"
#include "kit/event_queue.hpp"
#include "models/clock_block.hpp"
#include "models/gesture.hpp"
#include "models/instrument_body.hpp"
#include "models/part_schedule.hpp"
#include "models/played_touch.hpp"
#include "models/player_hands.hpp"
#include "models/player_reach.hpp"
#include "models/stand_limbs.hpp"

namespace grms
{
class InstrumentPlayer
{
public:
    virtual ~InstrumentPlayer() = default;

    // the instruments it plays, as the graph numbers its voices, in its own order
    virtual const std::vector<std::size_t>& instruments() const = 0;

    // message thread: who plays, where each of its instruments stands for them (in its own order), the limbs their
    // stand leaves each; from the next block on
    virtual void set_hands(const PlayerHands&) {}
    virtual void set_reach(const PlayerReach&) {}
    virtual void set_limbs(const StandLimbs&) {}

    // message thread: what its instrument `instrument` (in its own order), made of `body`, plays along the song, from
    // the next block on (the parts read along the clock: none by default)
    virtual void set_song(std::size_t, const InstrumentBody&, const PartSchedule&) {}

    // audio thread, at the start of each block: where the song's clock is, the block starting at sample `start`
    virtual void follow(const ClockBlock&, std::int64_t) {}

    // audio thread: whether one of its instruments has `note` (a gesture for any instrument goes to who has it)
    virtual bool has_note(int) const { return false; }

    // audio thread, at the start of each block, after the instruments took their models: its newest settings
    virtual void update() = 0;

    // audio thread: a gesture at sample `now`, on its instrument `instrument` (in its own order; none: whichever has
    // its note), played if the player can, counted if not
    virtual void play(const Gesture& gesture, std::optional<std::size_t> instrument, std::int64_t now) = 0;

    // audio thread: every finger it holds lifted at sample `now`, as it leaves the graph (none stays laid on an
    // instrument)
    virtual void let_go(std::int64_t now) = 0;

    // audio thread: the next sample one of its fingers waits for, if one waits; what is due by `now`, played
    virtual std::optional<std::int64_t> next_due() const = 0;
    virtual void run_due(std::int64_t now) = 0;

    // any thread but the audio one: the gestures it could not play since it was last asked
    virtual std::uint64_t refused() = 0;

    // one thread but the audio one: the oldest touch its hands played (or it refused) not yet read
    std::optional<PlayedTouch> played() { return touches_.pop(); }

    // message thread, before it plays: what it does told through `outer` (a player it is part of)
    void report_to(InstrumentPlayer& outer) { told_ = &outer; }

protected:
    // audio thread: what a hand did (dropped when the interface reads no more)
    void tell(const PlayedTouch& touch) { told_->touches_.push(touch); }

private:
    EventQueue<PlayedTouch, session::PLAYED_TOUCHES> touches_;
    InstrumentPlayer* told_ = this;
};
} // namespace grms
