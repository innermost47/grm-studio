// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The instruments the audio graph plays and who plays them (session/audio_graph.hpp), made on the message thread and
// taken by the audio thread at the start of a block: each instrument in the session's order (the number a gesture
// names it by), with the place it keeps in the graph as long as it stays (its part, its loudest), the scene's source
// each of its points sounds through, and the player who plays it (which of theirs it is). A new roster is a new
// revision; what the graph is sent for its instruments carries the revision it was made for (models/stamped.hpp).
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

namespace grms
{
class InstrumentVoice;
class InstrumentPlayer;

struct GraphRoster
{
    struct Instrument
    {
        InstrumentVoice* voice = nullptr;
        std::size_t place = 0;
        std::vector<std::size_t> sources;  // the scene's source of each point, in the voice's order
        std::optional<std::size_t> player = std::nullopt; // none: silent
        std::size_t index = 0;             // which of the player's instruments it is
    };

    std::uint64_t revision = 0;
    std::vector<Instrument> instruments;
    std::vector<InstrumentVoice*> voices;     // each instrument's, in the same order (the air's sympathy)
    std::vector<InstrumentPlayer*> players;
};
} // namespace grms
