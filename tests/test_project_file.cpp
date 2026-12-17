// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A project saved and opened again (session/project/project_file.hpp; Anthony, 16/12/2026): the same project, to the
// last bit (room, air, head, listener, players with their names, places and postures, named instruments of their kind,
// hand pans with their parts and every kind of hit, cards with their variants and order, loop, tempo); a member
// missing at its default; a project of the first form (hand pans, 17/12/2026) read the same; a file of another kind,
// of a newer form, or with a part, field, variant, player or instrument kind that does not exist refused, saying
// where; saved over the last file, nothing left beside it. A didgeridoo (its bore held, eaten by termites, leaning on
// its support, a part of two bars of 7/8 written with a profile, a knot drawn by hand) read back the same; a lane or
// knot it does not have, a lane of another length, a wall that is not one refused, saying where.
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "instruments/didgeridoo/bore_designer.hpp"
#include "instruments/didgeridoo/didgeridoo_feel.hpp"
#include "instruments/didgeridoo/didgeridoo_lanes.hpp"
#include "instruments/didgeridoo/didgeridoo_profiles.hpp"
#include "models/didgeridoo/didgeridoo_body.hpp"
#include "models/studio_project.hpp"
#include "modules/feel/feel_part.hpp"
#include "modules/feel/feel_profiles.hpp"
#include "session/project/project_file.hpp"
#include "support/hand_pan_bodies.hpp"
#include "support/test_report.hpp"

using namespace grms;

namespace
{
StudioProject a_project()
{
    StudioProject p;
    p.room_name = "Rehearsal \"B\", 2nd floor";
    p.room.size = {7.3, 5.1, 2.9};
    p.room.faces = {SurfaceMaterialId::wood_16mm,          SurfaceMaterialId::plasterboard,
                    SurfaceMaterialId::brickwork,          SurfaceMaterialId::curtains_cotton,
                    SurfaceMaterialId::carpet_tufted,      SurfaceMaterialId::ceiling_fissured_tile};
    p.room.furnished_share = 0.35;
    p.air = {295.15, 61.5, 100900.0};
    p.head = ListenerHead::ku100;
    p.listener = {{0.1, -0.2, 1.2}, 187.25, -3.0, 0.5};
    p.players = {Player{"Percussion", PlayerHands{}, {{1.0, 2.0, 0.0}, 30.0}, Posture::standing},
                 Player{"Player 2", PlayerHands{Handedness::left_handed, 0.8, 9.5}, {}, Posture::seated}};
    PlacedInstrument kurd;
    test::pan(kurd).settings.notes = {50, 57, 58, 60, 62, 64, 65, 67, 69};
    test::pan(kurd).settings.on_lap = true;
    test::pan(kurd).settings.instrument_seed = 4000000000u;
    test::pan(kurd).settings.stereo_width = 1.0 / 3.0;
    test::pan(kurd).settings.mistuning_amount = 0.1;
    kurd.pose = {{1.5, -0.4, 0.8}, 180.0, 10.0, 0.0};
    handpan::HandPanPart groove{"Groove", {}};
    groove.pattern.signature = {6, 8};
    groove.pattern.steps_per_beat = 2;
    groove.pattern.bars = 2;
    groove.pattern.hits = {{0, 0, 0.0, 0.0, 0.9},
                           {3, 4, -0.31, 0.12, 0.2, HandChoice::left},
                           {5, 2, 0.5, -0.5, 0.5, HandChoice::right, handpan::HitKind::muted, 3, 0.75},
                           {11, 7, 0.0, 0.0, 0.6, HandChoice::automatic, handpan::HitKind::harmonic_fifth, 2, 0.4},
                           {23, 8, 0.25, 0.0, 0.7, HandChoice::automatic, handpan::HitKind::harmonic_octave, 1, 1.0}};
    test::pan(kurd).parts = {groove, {"Fill", {}}};
    PlacedInstrument celtic;
    test::pan(celtic).settings.notes = {50, 57, 60, 62, 64, 65, 67, 69, 72};
    celtic.pose = {{2.0, 1.1, 0.8}, -90.0, 0.0, 0.0};
    celtic.player = 1;
    kurd.others = {GhostChoice::nearby, GhostChoice::hidden}; // what its roll shows of the celtic
    p.instruments = {kurd, celtic};
    Section intro;
    intro.name = "Intro";
    intro.variants = {{{0, Section::NO_PART}}};
    Section outro;
    outro.name = "Outro \xE2\x99\xAD";
    outro.variants = {{{0}}, {{1, Section::NO_PART}}, {{}}};
    outro.order = {0, 0, 2, 1};
    outro.repeats = 4;
    outro.folded = true;
    outro.bars = 2;
    outro.signature = {7, 8};
    p.conductor.sections = {intro, outro};
    p.conductor.loop = true;
    p.conductor.selected_first = 1;
    p.conductor.selected_last = 1;
    p.tempo = 103.5;
    return p;
}

// the project with a didgeridoo for its first player
StudioProject with_didgeridoo()
{
    StudioProject p = a_project();
    didgeridoo::DidgeridooBody body;
    body.design = didgeridoo::BoreDesigner::held({1.7, 0.045, 0.1, 0.5});
    body.wall = didgeridoo::BoreWall::termite;
    body.tree = 9007199254740991ULL; // the largest seed a file keeps exactly
    body.supported = true;
    didgeridoo::DidgeridooPart groove = didgeridoo::DidgeridooLanes::blank("Groove", {7, 8}, 2);
    const didgeridoo::DidgeridooFeel feel;
    const std::size_t knots = groove.lanes.knots.front().size();
    feel::FeelProfiles::apply(groove.lanes, feel, groove.signature, didgeridoo::DidgeridooProfiles::all()[2], 0, knots);
    if (!groove.lanes.zones.empty())
        groove.lanes.zones.front().points.front().edit = 0.25;
    body.parts = {groove, didgeridoo::DidgeridooLanes::blank("Rest", {4, 4}, 1)};
    PlacedInstrument blown;
    blown.name = "Bass";
    blown.body = body;
    blown.pose = {{1.3, 2.0, 1.5}, 30.0, -60.0, 0.0};
    p.instruments.push_back(blown);
    return p;
}

// the error ProjectFile::read gives `text`, or "" when it reads it
std::string refusal(const std::string& text)
{
    try
    {
        ProjectFile::read(text);
    }
    catch (const std::exception& e)
    {
        return e.what();
    }
    return "";
}

std::string replaced(std::string text, const std::string& from, const std::string& to)
{
    const std::size_t at = text.find(from);
    return at == std::string::npos ? "" : text.replace(at, from.size(), to);
}
} // namespace

int main()
{
    test::TestReport report("project_file");

    const StudioProject project = a_project();
    const std::string written = ProjectFile::write(project);
    report.expect(ProjectFile::read(written) == project && ProjectFile::write(ProjectFile::read(written)) == written,
                  "the project read back the same, to the last bit, and written the same again");
    report.expect(written.starts_with("{\n  \"format\": \"GRM Studio project\",\n  \"version\": 2,\n") &&
                      written.find("\"instruments\": [\n      {\n        \"kind\": \"hand_pan\",") != std::string::npos,
                  "the file says what it is and its form's version first, each instrument its kind first");

    StudioProject defaults;
    defaults.room.size = {8.0, 6.0, 2.8};
    report.expect(ProjectFile::read("{\"format\": \"GRM Studio project\", \"version\": 1,"
                                    " \"project\": {\"room\": {\"size\": [8, 6, 2.8]}}}") == defaults &&
                      refusal("{\"format\": \"GRM Studio project\", \"version\": 1, \"project\": {}}")
                          .starts_with("room.size: "),
                  "a member missing at its default, but never a room with no size");

    const StudioProject unnamed = ProjectFile::read(
        "{\"format\": \"GRM Studio project\", \"version\": 1, \"project\": {\"room\": {\"size\": [8, 6, 2.8]},"
        " \"players\": [{}, {}], \"hand_pans\": [{\"notes\": [50], \"pose\": {}},"
        " {\"notes\": [50], \"pose\": {}, \"player\": 1}]}}");
    report.expect(unnamed.players.size() == 2 && unnamed.players[1].name == "Player 2" &&
                      unnamed.players[1].posture == Posture::seated && unnamed.instruments.size() == 2 &&
                      unnamed.instruments[1].name == "Hand pan 2",
                  "a player or hand pan with no name named after its place, a player with no posture seated");
    // the same project as the first form wrote it: hand pans, no kind
    std::string hand_pans = replaced(written, "\"version\": 2", "\"version\": 1");
    hand_pans = replaced(hand_pans, "\"instruments\":", "\"hand_pans\":");
    for (std::size_t at; (at = hand_pans.find("\"kind\": \"hand_pan\",")) != std::string::npos;)
        hand_pans.erase(at, std::string("\"kind\": \"hand_pan\",").size());
    report.expect(ProjectFile::read(hand_pans) == project,
                  "a project of the first form read the same: its hand pans the instruments");

    report.expect(refusal("{\"format\": \"something else\", \"version\": 1, \"project\": {}}") ==
                          "not a GRM Studio project" &&
                      refusal("[]") == "not a GRM Studio project" &&
                      refusal("{\"format\": \"GRM Studio project\", \"version\": 3, \"project\": {}}")
                          .starts_with("a project saved by a newer GRM Studio"),
                  "a file of another kind, or of a newer form, refused");

    const std::string no_field = replaced(written, "\"field\": 8", "\"field\": 9");
    const std::string no_part = replaced(written, "[1, -1]", "[2, -1]");
    const std::string no_variant = replaced(written, "[0, 0, 2, 1]", "[0, 0, 3, 1]");
    const std::string no_player = replaced(written, "\"player\": 1", "\"player\": 2");
    const std::string no_kind = replaced(written, "\"kind\": \"muted\"", "\"kind\": \"slapped\"");
    const std::string no_instrument = replaced(written, "\"kind\": \"hand_pan\"", "\"kind\": \"theremin\"");
    report.expect(refusal(no_field).starts_with("instruments[0].parts[0].hits[4].field: ") &&
                      refusal(no_part).starts_with("conductor.sections[1].variants[1][0]: ") &&
                      refusal(no_variant).starts_with("conductor.sections[1].order[2]: ") &&
                      refusal(no_player).starts_with("instruments[1].player: ") &&
                      refusal(no_kind).starts_with("instruments[0].parts[0].hits[2].kind: ") &&
                      refusal(no_instrument).starts_with("instruments[0].kind: "),
                  "a field, part, variant, player, hit or instrument kind that does not exist refused, saying where (" +
                      refusal(no_instrument) + ")");
    report.expect(refusal(replaced(written, "\"tempo\": 103.5", "\"tempo\": 1000")).starts_with("tempo: ") &&
                      refusal(replaced(written, "\"bars\": 2,\n            \"hits\"", "\"bars\": 0,\n            \"hits\""))
                          .starts_with("instruments[0].parts[0].bars: ") &&
                      refusal(replaced(written, "\"signature\": [7, 8]", "\"signature\": [7, 6]"))
                          .starts_with("conductor.sections[1].signature: "),
                  "a value out of its range refused (tempo, bars, the beat's note)");

    const StudioProject blown = with_didgeridoo();
    const std::string with_blown = ProjectFile::write(blown);
    report.expect(!std::get<didgeridoo::DidgeridooBody>(blown.instruments[2].body).parts[0].lanes.zones.empty() &&
                      ProjectFile::read(with_blown) == blown &&
                      with_blown.find("\"kind\": \"didgeridoo\"") != std::string::npos,
                  "a didgeridoo, its bore, its walls and its parts' Feel lanes read back the same, to the last bit");
    report.expect(refusal(replaced(with_blown, "\"Breath\": [", "\"Breeze\": [")).starts_with(
                      "instruments[2].parts[0].lanes.knots.Breeze: ") &&
                      refusal(replaced(with_blown, "\"Voice\": [0", "\"Voice\": [7"))
                          .starts_with("instruments[2].parts[0].lanes.knots.Voice[0]: ") &&
                      refusal(replaced(with_blown, "\"bars\": 2,\n            \"lanes\"",
                                       "\"bars\": 1,\n            \"lanes\""))
                          .starts_with("instruments[2].parts[0].lanes.knots.") &&
                      refusal(replaced(with_blown, "\"termite\"", "\"bamboo\"")).starts_with("instruments[2].wall: "),
                  "a lane or knot it does not have, a lane of another length, a wall that is not one refused (" +
                      refusal(replaced(with_blown, "\"Breath\": [", "\"Breeze\": [")) + ")");

    const std::filesystem::path folder = std::filesystem::temp_directory_path() / "grms_test_project_file";
    std::filesystem::remove_all(folder);
    std::filesystem::create_directories(folder);
    const std::filesystem::path file = folder / (std::u8string(u8"Song \u00e9") + u8".grms");
    ProjectFile::save(file, project);
    StudioProject changed = project;
    changed.tempo = 120.0;
    ProjectFile::save(file, changed); // over the last one
    std::size_t files = 0;
    for ([[maybe_unused]] const auto& entry : std::filesystem::directory_iterator(folder))
        ++files;
    report.expect(ProjectFile::load(file) == changed && files == 1,
                  "saved over the last file (a name with an accent), opened the same, nothing left beside it");
    bool missing = false;
    try
    {
        ProjectFile::load(folder / "nowhere.grms");
    }
    catch (const std::runtime_error&)
    {
        missing = true;
    }
    report.expect(missing, "a file that is not there refused");
    std::filesystem::remove_all(folder);
    return report.finish();
}
