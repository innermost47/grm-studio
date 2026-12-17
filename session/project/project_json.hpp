// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A project (models/studio_project.hpp) as a JSON value, and back (session/project/project_file.hpp writes it). Every
// value read is checked: a number out of its range, a part, field, variant or player that does not exist refuse the
// whole project (JsonError, saying where: "instruments[0].parts[1].pattern.hits[3].field"), never half of it opened.
// A member missing takes its default (models/), so a project stays readable when the form grows; a member unknown is
// left. Each instrument says its kind (constants/catalogue.hpp: its id), then what that kind is made of; a project of
// the first form ("hand_pans") is read as hand pans. Enums are written by name; a room's materials by their place in
// the table, which only grows (models/surface_material_id.hpp).
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include "constants/catalogue.hpp"
#include "constants/feel.hpp"
#include "constants/handpan/sound.hpp"
#include "constants/midi.hpp"
#include "constants/parts.hpp"
#include "constants/transport.hpp"
#include "kit/json_error.hpp"
#include "kit/json_reader.hpp"
#include "kit/json_value.hpp"
#include "instruments/didgeridoo/bore_designer.hpp"
#include "instruments/didgeridoo/didgeridoo_feel.hpp"
#include "instruments/didgeridoo/didgeridoo_lanes.hpp"
#include "models/didgeridoo/didgeridoo_body.hpp"
#include "models/ghost_choice.hpp"
#include "models/instrument_body.hpp"
#include "models/studio_project.hpp"
#include "modules/feel/feel_part.hpp"
#include "modules/feel/lanes_json.hpp"
#include "modules/instruments/instrument_bodies.hpp"
#include "session/parts/part_list_editor.hpp"
#include "session/players/stand_installer.hpp"
#include "session/players/stand_names.hpp"
#include "models/surface_material_id.hpp"

namespace grms
{
class ProjectJson : private JsonReader
{
public:
    static JsonValue of(const StudioProject& project)
    {
        JsonValue players = JsonValue::array();
        for (const Player& player : project.players)
            players.push(JsonValue::object()
                             .set("name", JsonValue::of(player.name))
                             .set("handedness", name(player.hands.handedness, HANDEDNESS))
                             .set("weak_hand_speed", JsonValue::of(player.hands.weak_hand_speed))
                             .set("tap_rate", JsonValue::of(player.hands.tap_rate))
                             .set("place", of(player.place))
                             .set("posture", name(player.posture, POSTURES)));
        JsonValue instruments = JsonValue::array();
        for (const PlacedInstrument& instrument : project.instruments)
            instruments.push(of(instrument));
        JsonValue sections = JsonValue::array();
        for (const Section& section : project.conductor.sections)
            sections.push(of(section));
        return JsonValue::object()
            .set("room_name", JsonValue::of(project.room_name))
            .set("room", of(project.room))
            .set("air", JsonValue::object()
                            .set("temperature", JsonValue::of(project.air.temperature))
                            .set("relative_humidity", JsonValue::of(project.air.relative_humidity))
                            .set("pressure", JsonValue::of(project.air.pressure)))
            .set("head", name(project.head, HEADS))
            .set("listener", of(project.listener))
            .set("players", std::move(players))
            .set("instruments", std::move(instruments))
            .set("conductor", JsonValue::object()
                                  .set("sections", std::move(sections))
                                  .set("loop", JsonValue::of(project.conductor.loop))
                                  .set("selected_first", whole(project.conductor.selected_first))
                                  .set("selected_last", whole(project.conductor.selected_last)))
            .set("tempo", JsonValue::of(project.tempo));
    }

    static StudioProject project(const JsonValue& value)
    {
        const StudioProject fallback;
        StudioProject read;
        read.room_name = text(value, "room_name", fallback.room_name);
        read.room = inside("room", [&] { return room(member(value, "room")); });
        read.air = inside("air", [&] { return air(member(value, "air")); });
        read.head = choice(value, "head", fallback.head, HEADS);
        read.listener = inside("listener", [&] { return pose(member(value, "listener")); });
        std::vector<std::size_t> unplaced; // players a file of an earlier form gave no place
        if (value.find("players") != nullptr)
        {
            std::size_t index = 0;
            read.players = list<Player>(value, "players", [&](const JsonValue& item) {
                if (item.find("place") == nullptr)
                    unplaced.push_back(index);
                return player(item, index++);
            });
        }
        if (read.players.empty())
            throw JsonError("players: a project has at least one player");
        const bool first_form = value.find("instruments") == nullptr;
        std::size_t index = 0;
        read.instruments =
            list<PlacedInstrument>(value, first_form ? "hand_pans" : "instruments", [&](const JsonValue& item) {
                return instrument(item, first_form, read.players.size(), index++);
            });
        for (const std::size_t p : unplaced) // behind their first instrument, as if they had installed it
        {
            const auto first = std::ranges::find(read.instruments, p, &PlacedInstrument::player);
            if (first != read.instruments.end())
                read.players[p].place = StandInstaller::place_for(InstrumentBodies::kind(first->body), first->pose);
        }
        read.conductor = inside("conductor", [&] { return conductor(member(value, "conductor"), read.instruments); });
        read.tempo = number(value, "tempo", fallback.tempo, transport::TEMPO_MIN, transport::TEMPO_MAX);
        return read;
    }

private:
    // the bounds of a value only its definition bounds
    static constexpr double ANY = std::numeric_limits<double>::max();
    static constexpr double POSITIVE = std::numeric_limits<double>::min();

    template <typename E>
    using Names = std::array<std::pair<E, const char*>, 2>;

    static constexpr Names<ListenerHead> HEADS{{{ListenerHead::kemar, "kemar"}, {ListenerHead::ku100, "ku100"}}};
    static constexpr Names<Handedness> HANDEDNESS{
        {{Handedness::right_handed, "right_handed"}, {Handedness::left_handed, "left_handed"}}};
    static constexpr Names<didgeridoo::BoreWall> WALLS{
        {{didgeridoo::BoreWall::smooth, "smooth"}, {didgeridoo::BoreWall::termite, "termite"}}};
    static constexpr Names<Posture> POSTURES{{{Posture::seated, "seated"}, {Posture::standing, "standing"}}};
    static constexpr std::array<std::pair<GhostChoice, const char*>, 3> GHOSTS{
        {{GhostChoice::nearby, "nearby"}, {GhostChoice::shown, "shown"}, {GhostChoice::hidden, "hidden"}}};
    static constexpr std::array<std::pair<HandChoice, const char*>, 3> HANDS{
        {{HandChoice::automatic, "automatic"}, {HandChoice::left, "left"}, {HandChoice::right, "right"}}};
    static constexpr std::array<std::pair<handpan::HitKind, const char*>, 4> KINDS{
        {{handpan::HitKind::strike, "strike"},
         {handpan::HitKind::muted, "muted"},
         {handpan::HitKind::harmonic_fifth, "harmonic_fifth"},
         {handpan::HitKind::harmonic_octave, "harmonic_octave"}}};

    // ---- written


    static JsonValue of(const Vector3& v)
    {
        return JsonValue::array().push(JsonValue::of(v.x)).push(JsonValue::of(v.y)).push(JsonValue::of(v.z));
    }

    static JsonValue of(const Pose& pose)
    {
        return JsonValue::object()
            .set("position", of(pose.position))
            .set("yaw", JsonValue::of(pose.yaw))
            .set("pitch", JsonValue::of(pose.pitch))
            .set("roll", JsonValue::of(pose.roll));
    }

    static JsonValue of(const ShoeboxRoom& room)
    {
        JsonValue faces = JsonValue::array();
        for (const SurfaceMaterialId face : room.faces)
            faces.push(whole(static_cast<long long>(face)));
        return JsonValue::object()
            .set("size", of(room.size))
            .set("faces", std::move(faces))
            .set("furnished_share", JsonValue::of(room.furnished_share));
    }

    static JsonValue of(const TimeSignature& signature)
    {
        return JsonValue::array().push(whole(signature.numerator)).push(whole(signature.denominator));
    }

    static JsonValue of(const PlacedInstrument& instrument)
    {
        JsonValue others = JsonValue::array();
        for (const GhostChoice choice : instrument.others)
            others.push(name(choice, GHOSTS));
        JsonValue written = JsonValue::object()
                                .set("kind", JsonValue::of(std::string(InstrumentBodies::kind(instrument.body).id)))
                                .set("name", JsonValue::of(instrument.name));
        std::visit([&written](const auto& body) { of(body, written); }, instrument.body);
        return written.set("pose", of(instrument.pose))
            .set("player", whole(static_cast<long long>(instrument.player)))
            .set("others", std::move(others));
    }

    // what a didgeridoo is made of, set on `written`: its bore, its walls and tree, its parts' Feel lanes
    static void of(const didgeridoo::DidgeridooBody& didgeridoo, JsonValue& written)
    {
        const didgeridoo::BoreDesign& design = didgeridoo.design;
        JsonValue parts = JsonValue::array();
        for (const didgeridoo::DidgeridooPart& part : didgeridoo.parts)
            parts.push(JsonValue::object()
                           .set("name", JsonValue::of(part.name))
                           .set("signature", of(part.signature))
                           .set("bars", whole(part.bars))
                           .set("lanes", feel::LanesJson::of(part.lanes, feel_of_didgeridoo())));
        written
            .set("bore", JsonValue::object()
                             .set("length", JsonValue::of(design.length))
                             .set("mouth_diameter", JsonValue::of(design.mouth_diameter))
                             .set("end_diameter", JsonValue::of(design.end_diameter))
                             .set("flare_start", JsonValue::of(design.flare_start)))
            .set("wall", name(didgeridoo.wall, WALLS))
            .set("tree", JsonValue::of(static_cast<double>(didgeridoo.tree)))
            .set("supported", JsonValue::of(didgeridoo.supported))
            .set("parts", std::move(parts));
    }

    // what a hand pan is made of, set on `written`
    static void of(const handpan::HandPanBody& pan, JsonValue& written)
    {
        JsonValue notes = JsonValue::array();
        for (const int note : pan.settings.notes)
            notes.push(whole(note));
        JsonValue parts = JsonValue::array();
        for (const handpan::HandPanPart& part : pan.parts)
        {
            JsonValue hits = JsonValue::array();
            for (const handpan::PatternHit& hit : part.pattern.hits)
                hits.push(JsonValue::object()
                              .set("step", whole(hit.step))
                              .set("field", whole(hit.field))
                              .set("x", JsonValue::of(hit.x))
                              .set("y", JsonValue::of(hit.y))
                              .set("size", JsonValue::of(hit.size))
                              .set("hand", name(hit.hand, HANDS))
                              .set("kind", name(hit.kind, KINDS))
                              .set("length", whole(hit.length))
                              .set("press", JsonValue::of(hit.press)));
            parts.push(JsonValue::object()
                           .set("name", JsonValue::of(part.name))
                           .set("signature", of(part.pattern.signature))
                           .set("steps_per_beat", whole(part.pattern.steps_per_beat))
                           .set("bars", whole(part.pattern.bars))
                           .set("hits", std::move(hits)));
        }
        written.set("notes", std::move(notes))
            .set("on_lap", JsonValue::of(pan.settings.on_lap))
            .set("temperature", JsonValue::of(pan.settings.temperature))
            .set("instrument_seed", whole(pan.settings.instrument_seed))
            .set("stereo_width", JsonValue::of(pan.settings.stereo_width))
            .set("mistuning_amount", JsonValue::of(pan.settings.mistuning_amount))
            .set("parts", std::move(parts));
    }

    static JsonValue of(const Section& section)
    {
        JsonValue variants = JsonValue::array();
        for (const SectionVariant& variant : section.variants)
        {
            JsonValue parts = JsonValue::array();
            for (const int part : variant.parts)
                parts.push(whole(part));
            variants.push(std::move(parts));
        }
        JsonValue order = JsonValue::array();
        for (const int variant : section.order)
            order.push(whole(variant));
        return JsonValue::object()
            .set("name", JsonValue::of(section.name))
            .set("variants", std::move(variants))
            .set("order", std::move(order))
            .set("bars", whole(section.bars))
            .set("signature", of(section.signature))
            .set("repeats", whole(section.repeats))
            .set("folded", JsonValue::of(section.folded));
    }

    // ---- read

    static Vector3 vector(const JsonValue& object, const char* key, const Vector3& fallback)
    {
        const JsonValue* found = object.find(key);
        if (found == nullptr)
            return fallback;
        return inside(key, [&] {
            const std::vector<JsonValue>& items = found->items();
            if (items.size() != 3)
                throw JsonError(": three numbers expected");
            return Vector3{items[0].as_number(), items[1].as_number(), items[2].as_number()};
        });
    }

    static Pose pose(const JsonValue& object)
    {
        const Pose fallback;
        return {vector(object, "position", fallback.position), number(object, "yaw", fallback.yaw, -ANY, ANY),
                number(object, "pitch", fallback.pitch, -ANY, ANY), number(object, "roll", fallback.roll, -ANY, ANY)};
    }

    static TimeSignature signature(const JsonValue& object, const char* key)
    {
        const JsonValue* found = object.find(key);
        if (found == nullptr)
            return {};
        return inside(key, [&] {
            const std::vector<JsonValue>& items = found->items();
            if (items.size() != 2)
                throw JsonError(": two whole numbers expected");
            const auto denominator = static_cast<int>(integer(items[1], 1, 64));
            if ((denominator & (denominator - 1)) != 0)
                throw JsonError(": the beat's note is a power of two");
            return TimeSignature{static_cast<int>(integer(items[0], 1, 64)), denominator};
        });
    }

    static ShoeboxRoom room(const JsonValue& object)
    {
        ShoeboxRoom read;
        read.size = vector(object, "size", read.size);
        if (read.size.x <= 0.0 || read.size.y <= 0.0 || read.size.z <= 0.0)
            throw JsonError(".size: a room has a length, a width and a height");
        const std::vector<long long> faces = list<long long>(object, "faces", [](const JsonValue& face) {
            return integer(face, 0, static_cast<long long>(SurfaceMaterialId::count) - 1);
        });
        if (!faces.empty() && faces.size() != read.faces.size())
            throw JsonError(".faces: one material for each of the six faces");
        for (std::size_t f = 0; f < faces.size(); ++f)
            read.faces[f] = static_cast<SurfaceMaterialId>(faces[f]);
        read.furnished_share = number(object, "furnished_share", read.furnished_share, 0.0, 1.0);
        return read;
    }

    static AirConditions air(const JsonValue& object)
    {
        const AirConditions fallback;
        return {number(object, "temperature", fallback.temperature, POSITIVE, ANY),
                number(object, "relative_humidity", fallback.relative_humidity, 0.0, 100.0),
                number(object, "pressure", fallback.pressure, POSITIVE, ANY)};
    }

    // player `index` of the project (named after it when its name is missing)
    static Player player(const JsonValue& object, std::size_t index)
    {
        const Player fallback;
        Player read;
        read.name = text(object, "name", StandNames::player(index));
        read.hands = {choice(object, "handedness", fallback.hands.handedness, HANDEDNESS),
                      number(object, "weak_hand_speed", fallback.hands.weak_hand_speed, POSITIVE, ANY),
                      number(object, "tap_rate", fallback.hands.tap_rate, POSITIVE, ANY)};
        if (object.find("place") != nullptr)
            read.place = inside("place", [&] { return pose(member(object, "place")); });
        read.posture = choice(object, "posture", fallback.posture, POSTURES);
        return read;
    }

    static handpan::PatternHit hit(const JsonValue& object, const handpan::Pattern& pattern, int fields)
    {
        handpan::PatternHit read;
        read.step = small(object, "step", read.step, 0, pattern.step_count() - 1);
        read.field = small(object, "field", read.field, 0, fields - 1);
        read.x = number(object, "x", read.x, -1.0, 1.0);
        read.y = number(object, "y", read.y, -1.0, 1.0);
        read.size = number(object, "size", read.size, 0.0, 1.0);
        read.hand = choice(object, "hand", read.hand, HANDS);
        read.kind = choice(object, "kind", read.kind, KINDS);
        read.length = small(object, "length", read.length, 1, pattern.step_count());
        read.press = number(object, "press", read.press, 0.0, 1.0);
        return read;
    }

    static handpan::HandPanPart part(const JsonValue& object, int fields)
    {
        handpan::HandPanPart read;
        read.name = text(object, "name", read.name);
        read.pattern.signature = signature(object, "signature");
        read.pattern.steps_per_beat = small(object, "steps_per_beat", read.pattern.steps_per_beat, 1, 64);
        read.pattern.bars = small(object, "bars", read.pattern.bars, 1, parts::SECTION_BARS_MAX);
        read.pattern.hits = list<handpan::PatternHit>(
            object, "hits", [&](const JsonValue& item) { return hit(item, read.pattern, fields); });
        return read;
    }

    // instrument `index` of the project (named after it when its name is missing); of the first form, a hand pan
    static PlacedInstrument instrument(const JsonValue& object, bool first_form, std::size_t players, std::size_t index)
    {
        PlacedInstrument read;
        const std::string kind = first_form ? catalogue::HAND_PAN.id : text(object, "kind", "");
        if (kind == catalogue::HAND_PAN.id)
            read.body = hand_pan(object);
        else if (kind == catalogue::DIDGERIDOO.id)
            read.body = didgeridoo(object);
        else
            throw JsonError(".kind: \"" + kind + "\" is not an instrument this studio plays");
        read.name = text(object, "name", StandNames::instrument(InstrumentBodies::kind(read.body), index));
        read.pose = inside("pose", [&] { return pose(member(object, "pose")); });
        read.player = static_cast<std::size_t>(
            integer(object, "player", 0, 0, static_cast<long long>(players) - 1));
        read.others = list<GhostChoice>(object, "others", [](const JsonValue& item) { return spelled(item, GHOSTS); });
        return read;
    }

    // what a hand pan is made of
    static handpan::HandPanBody hand_pan(const JsonValue& object)
    {
        handpan::HandPanBody read;
        handpan::Settings& settings = read.settings;
        settings.notes = list<int>(object, "notes", [](const JsonValue& note) {
            return static_cast<int>(integer(note, 0, midi::NOTES - 1));
        });
        if (settings.notes.empty() || settings.notes.size() > static_cast<std::size_t>(handpan::MAX_FIELDS))
            throw JsonError(".notes: from one to " + std::to_string(handpan::MAX_FIELDS) + " fields");
        settings.on_lap = boolean(object, "on_lap", settings.on_lap);
        settings.temperature = number(object, "temperature", settings.temperature, POSITIVE, ANY);
        settings.instrument_seed =
            static_cast<unsigned>(integer(object, "instrument_seed", settings.instrument_seed, 0, UINT32_MAX));
        settings.stereo_width = number(object, "stereo_width", settings.stereo_width, 0.0, 1.0);
        settings.mistuning_amount = number(object, "mistuning_amount", settings.mistuning_amount, 0.0, ANY);
        const auto fields = static_cast<int>(settings.notes.size());
        read.parts = list<handpan::HandPanPart>(object, "parts",
                                                [&](const JsonValue& item) { return part(item, fields); });
        return read;
    }

    // what a didgeridoo is made of, its bore held within what was measured (instruments/didgeridoo/bore_designer.hpp)
    static didgeridoo::DidgeridooBody didgeridoo(const JsonValue& object)
    {
        didgeridoo::DidgeridooBody read;
        const JsonValue& bore = member(object, "bore");
        didgeridoo::BoreDesign& design = read.design;
        inside("bore", [&] {
            design.length = number(bore, "length", design.length, POSITIVE, ANY);
            design.mouth_diameter = number(bore, "mouth_diameter", design.mouth_diameter, POSITIVE, ANY);
            design.end_diameter = number(bore, "end_diameter", design.end_diameter, POSITIVE, ANY);
            design.flare_start = number(bore, "flare_start", design.flare_start, 0.0, 1.0);
            return 0;
        });
        design = didgeridoo::BoreDesigner::held(design);
        read.wall = choice(object, "wall", read.wall, WALLS);
        read.tree =
            static_cast<std::uint64_t>(integer(object, "tree", 0, 0, static_cast<long long>(feel::LARGEST_SEED)));
        read.supported = boolean(object, "supported", read.supported);
        read.parts = list<didgeridoo::DidgeridooPart>(object, "parts", [](const JsonValue& item) {
            didgeridoo::DidgeridooPart part;
            part.name = text(item, "name", part.name);
            part.signature = signature(item, "signature");
            part.bars = small(item, "bars", part.bars, 1, parts::SECTION_BARS_MAX);
            const std::size_t knots =
                feel::FeelPart::knot_count(didgeridoo::DidgeridooLanes::beats(part.signature, part.bars));
            part.lanes = inside("lanes", [&] {
                return feel::LanesJson::lanes(member(item, "lanes"), feel_of_didgeridoo(), knots);
            });
            return part;
        });
        return read;
    }

    // the didgeridoo as the Feel sees it, made once
    static const feel::FeelInstrument& feel_of_didgeridoo()
    {
        static const didgeridoo::DidgeridooFeel feel;
        return feel;
    }

    static Section section(const JsonValue& object, const std::vector<PlacedInstrument>& instruments)
    {
        Section read;
        read.name = text(object, "name", read.name);
        std::size_t instrument = 0;
        const auto played = [&](const JsonValue& index) {
            const long long parts =
                instrument < instruments.size() ? PartListEditor::count(instruments[instrument].body) : 0;
            return static_cast<int>(integer(index, Section::NO_PART, parts - 1));
        };
        std::vector<SectionVariant> variants = list<SectionVariant>(object, "variants", [&](const JsonValue& item) {
            SectionVariant variant;
            const std::vector<JsonValue>& parts = item.items();
            if (parts.size() > instruments.size())
                throw JsonError(": more parts than instruments");
            for (instrument = 0; instrument < parts.size(); ++instrument)
                variant.parts.push_back(inside("[" + std::to_string(instrument) + "]",
                                               [&] { return played(parts[instrument]); }));
            return variant;
        });
        if (variants.size() > static_cast<std::size_t>(parts::SECTION_VARIANTS_MAX))
            throw JsonError(".variants: at most " + std::to_string(parts::SECTION_VARIANTS_MAX));
        if (!variants.empty())
            read.variants = std::move(variants);
        read.bars = small(object, "bars", read.bars, 1, parts::SECTION_BARS_MAX);
        read.signature = signature(object, "signature");
        read.repeats = small(object, "repeats", read.repeats, 1, parts::SECTION_REPEATS_MAX);
        read.order = list<int>(object, "order", [&](const JsonValue& variant) {
            return static_cast<int>(integer(variant, 0, static_cast<long long>(read.variants.size()) - 1));
        });
        if (read.order.size() > static_cast<std::size_t>(parts::SECTION_REPEATS_MAX))
            throw JsonError(".order: at most one variant for each repeat");
        read.folded = boolean(object, "folded", read.folded);
        return read;
    }

    static Conductor conductor(const JsonValue& object, const std::vector<PlacedInstrument>& instruments)
    {
        Conductor read;
        read.sections =
            list<Section>(object, "sections", [&](const JsonValue& item) { return section(item, instruments); });
        read.loop = boolean(object, "loop", read.loop);
        const int last = static_cast<int>(read.sections.size()) - 1;
        read.selected_first = small(object, "selected_first", read.selected_first, -1, last);
        read.selected_last = small(object, "selected_last", read.selected_last, -1, last);
        return read;
    }
};
} // namespace grms
