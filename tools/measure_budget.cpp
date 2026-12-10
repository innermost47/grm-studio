// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// What the audio thread and the solver spend on this machine, part by part (ticket 10), printed as Markdown tables
// for docs/real-time-budget.md. Not a test: timings depend on the machine and on what else it runs. Build it in
// Release. Each part is warmed up, then timed block after block (kit/cost_meter.hpp), on one core unless said:
//
//   - the room's tail alone (a scene without sources);
//   - one source heard along N paths, its tail subtracted, from one path to every image up to the mixing time;
//   - the hand pan (D Kurd, its nine fields ringing);
//   - the solver: a room designed, a source designed along N paths;
//   - the cost network (scene/cost_network.hpp) solved from small scenes, its predictions of larger ones measured;
//   - the start-up probe (scene/cost_probe.hpp), on one thread and eight;
//   - eight sources heard on 1 to 16 threads (kit/realtime_workers.hpp), each block at its time, the helpers sleeping
//     between blocks or spinning through them;
//   - the hand pan from its ten points (ticket 23): its engine's outputs, the paths hand pans get with the probe's
//     costs, and the same paths shared by ten sources or by fewer (the size of a thread's task).
//
// In the 8 m test studio (tests/support/test_rooms.hpp), heard through the KEMAR, the source and the listener where
// the start-up probe puts them (constants/budget.hpp).
#include <algorithm>
#include <array>
#include <chrono>
#include <cstddef>
#include <cstdio>
#include <deque>
#include <exception>
#include <memory>
#include <thread>
#include <utility>
#include <vector>

#include "constants/handpan/scales.hpp"
#include "instruments/handpan/handpan_engine.hpp"
#include "instruments/handpan/handpan_instrument.hpp"
#include "instruments/handpan/shell_layout.hpp"
#include "discover.hpp"
#include "constants/budget.hpp"
#include "kit/cost_meter.hpp"
#include "kit/realtime_workers.hpp"
#include "models/air_conditions.hpp"
#include "models/cost_case.hpp"
#include "models/cost_model.hpp"
#include "models/cost_stats.hpp"
#include "models/cost_timing.hpp"
#include "models/machine_costs.hpp"
#include "models/scene_time.hpp"
#include "models/handpan/settings.hpp"
#include "models/hrir_set.hpp"
#include "models/instrument_placement.hpp"
#include "models/listener_head.hpp"
#include "models/pose.hpp"
#include "models/source_placement.hpp"
#include "scene/listener/head_files.hpp"
#include "scene/listener/sofa_reader.hpp"
#include "scene/cost_network.hpp"
#include "scene/cost_probe.hpp"
#include "scene/instrument_points.hpp"
#include "scene/path_allocation.hpp"
#include "scene/room_scene.hpp"
#include "scene/scene_designer.hpp"
#include "scene/sources/omnidirectional.hpp"
#include "scene/time_budget.hpp"
#include "support/test_rooms.hpp"

using namespace grms;

namespace
{
constexpr std::array<double, 3> RATES{44100.0, 48000.0, 96000.0};
constexpr std::array<int, 3> BLOCKS{64, 128, 256};
constexpr int REFERENCE_BLOCK = 128;       // the block the rates are compared at
constexpr double REFERENCE_RATE = 48000.0; // the rate the blocks and the budgets are compared at
constexpr std::array<std::size_t, 7> PATHS{1, 8, 32, 64, 128, 256, SceneDesigner::EVERY_IMAGE};

constexpr double WARMUP_SECONDS = 0.3; // of sound before timing: every path faded in, the tail filled
constexpr std::size_t MIN_RUNS = 200;
constexpr double TIMED_SECONDS = 0.4; // per case
constexpr std::size_t PACED_RUNS = 1000; // blocks, each at its time as the sound card asks

constexpr std::size_t PARALLEL_SOURCES = 8;
constexpr std::size_t PARALLEL_PATHS = 64;
constexpr std::array<std::size_t, 5> HELPERS{0, 1, 3, 7, 15};
constexpr std::array<double, 2> SPINS{0.0, 0.01}; // s: asleep between blocks, or spinning through them

constexpr std::array<std::size_t, 2> PROBE_THREADS{1, 8}; // the start-up probe on one thread, then eight
constexpr double AFFORDED_SHARE = 0.5;                    // of each block, to tell what the machine affords
constexpr std::array<std::size_t, 4> AFFORDED_SOURCES{1, 4, 8, 16};
constexpr std::array<std::size_t, 4> AFFORDED_HAND_PANS{1, 2, 4, 8};

// the size of a thread's task: these paths shared by 1 to 20 sources, on eight threads asleep between blocks
constexpr std::size_t GRAIN_PATHS = 320;
constexpr std::array<std::size_t, 5> GRAIN_SOURCES{1, 2, 5, 10, 20};
constexpr std::size_t GRAIN_HELPERS = 7;

// the cost network solved from the start-up probe's small scenes (constants/budget.hpp), then asked to predict larger
// ones (sources, paths each)
constexpr std::array<std::pair<std::size_t, std::size_t>, 10> MODEL_LARGE{
    {{1, 96}, {1, 128}, {1, 160}, {1, 192}, {1, 224}, {2, 48}, {2, 64}, {2, 96}, {4, 32}, {8, 64}}};

const Pose SOURCE{{3.0, 3.0, 0.8}};
const Pose LISTENER{{4.5, 3.0, 1.2}, 180.0};

double ms(double seconds) { return seconds * 1e3; }

double us(double seconds) { return seconds * 1e6; }

// the share of the block's real time a cost takes (%)
double share(double seconds, int block, double rate) { return 100.0 * seconds * rate / block; }

// a scene of `sources` sources (0: the tail alone) along `paths` paths each, rendered block after block (paced: each
// block at its time), as the start-up probe renders its own
CostCase scene_case(const SceneDesigner& designer, std::size_t sources, std::size_t paths, int block,
                    RealtimeWorkers* workers = nullptr, bool paced = false)
{
    const CostTiming timing{WARMUP_SECONDS, TIMED_SECONDS, paced ? PACED_RUNS : MIN_RUNS, paced};
    return CostProbe::measured(designer, sources, paths, block, timing, workers);
}

CostStats scene_cost(const SceneDesigner& designer, std::size_t sources, std::size_t paths, int block,
                     RealtimeWorkers* workers = nullptr, bool paced = false)
{
    return scene_case(designer, sources, paths, block, workers, paced).cost;
}

handpan::HandpanModel d_kurd(double rate)
{
    handpan::Settings settings;
    settings.notes.assign(handpan::D_KURD.begin(), handpan::D_KURD.end());
    return handpan::HandpanInstrument::solve(settings, rate);
}

// the hand pan (D Kurd, every field struck) rendering a block in its `output`
CostStats hand_pan_cost(double rate, int block, handpan::EngineOutput output = handpan::EngineOutput::mono)
{
    const handpan::HandpanModel model = d_kurd(rate);
    handpan::HandpanEngine engine(output);
    engine.set_model(&model.sound());
    for (const int note : handpan::D_KURD)
        engine.strike(note, 100);
    std::vector<std::vector<float>> out(static_cast<std::size_t>(engine.channel_count()),
                                        std::vector<float>(static_cast<std::size_t>(block)));
    std::vector<float*> channels;
    for (std::vector<float>& channel : out)
        channels.push_back(channel.data());
    const auto work = [&] { engine.render(channels.data(), block); };
    return CostMeter::measure(work, 1, MIN_RUNS, TIMED_SECONDS);
}

// the paths each source of a scene (the energies of each one's images, nearest first) gets within AFFORDED_SHARE of
// each block, with these costs
std::vector<std::size_t> afforded(const std::vector<std::vector<double>>& scene, const MachineCosts& costs)
{
    const TimeBudget budget(SceneTime{costs, AFFORDED_SHARE});
    return PathAllocation::allocate(scene, SceneDesigner::EVERY_IMAGE,
                                    [&](const std::vector<std::size_t>& held, std::size_t s) {
                                        return budget.affords(held, s);
                                    });
}

void print_rates(const std::deque<SceneDesigner>& designers)
{
    std::printf("\n### The audio thread, by sample rate (block of %d samples)\n\n", REFERENCE_BLOCK);
    std::printf("| Part | Rate | Median (us) | p99 (us) | Share of the block (median / p99) |\n");
    std::printf("|---|---|---|---|---|\n");
    for (const SceneDesigner& designer : designers)
    {
        const double rate = designer.sample_rate();
        const CostStats tail = scene_cost(designer, 0, 1, REFERENCE_BLOCK);
        std::printf("| room tail | %.1f kHz | %.1f | %.1f | %.2f %% / %.2f %% |\n", rate / 1e3, us(tail.median),
                    us(tail.p99), share(tail.median, REFERENCE_BLOCK, rate), share(tail.p99, REFERENCE_BLOCK, rate));
        const CostStats pan = hand_pan_cost(rate, REFERENCE_BLOCK);
        std::printf("| hand pan (9 fields ringing) | %.1f kHz | %.1f | %.1f | %.2f %% / %.2f %% |\n", rate / 1e3,
                    us(pan.median), us(pan.p99), share(pan.median, REFERENCE_BLOCK, rate),
                    share(pan.p99, REFERENCE_BLOCK, rate));
        for (const std::size_t paths : PATHS)
        {
            const CostCase measured = scene_case(designer, 1, paths, REFERENCE_BLOCK);
            const CostStats& source = measured.cost;
            const double median = source.median - tail.median, p99 = source.p99 - tail.median;
            std::printf("| one source, %zu paths%s | %.1f kHz | %.1f | %.1f | %.2f %% / %.2f %% |\n",
                        measured.paths, paths == SceneDesigner::EVERY_IMAGE ? " (every image)" : "",
                        rate / 1e3, us(median), us(p99), share(median, REFERENCE_BLOCK, rate),
                        share(p99, REFERENCE_BLOCK, rate));
        }
    }
}

void print_blocks(const SceneDesigner& designer)
{
    const double rate = designer.sample_rate();
    std::printf("\n### The audio thread, by block (%.1f kHz)\n\n", rate / 1e3);
    std::printf("| Part | Block | Median (us) | Share of the block (median / p99) |\n");
    std::printf("|---|---|---|---|\n");
    for (const int block : BLOCKS)
    {
        const CostStats tail = scene_cost(designer, 0, 1, block);
        const CostStats source = scene_cost(designer, 1, 64, block);
        const CostStats pan = hand_pan_cost(rate, block);
        std::printf("| room tail | %d | %.1f | %.2f %% / %.2f %% |\n", block, us(tail.median),
                    share(tail.median, block, rate), share(tail.p99, block, rate));
        std::printf("| one source, 64 paths | %d | %.1f | %.2f %% / %.2f %% |\n", block,
                    us(source.median - tail.median), share(source.median - tail.median, block, rate),
                    share(source.p99 - tail.median, block, rate));
        std::printf("| hand pan | %d | %.1f | %.2f %% / %.2f %% |\n", block, us(pan.median),
                    share(pan.median, block, rate), share(pan.p99, block, rate));
    }
}

void print_cores(const SceneDesigner& designer)
{
    const double rate = designer.sample_rate();
    std::printf("\n### Sources heard in parallel (%.1f kHz, block of %d)\n\n", rate / 1e3, REFERENCE_BLOCK);
    std::printf("%zu sources of %zu paths each and the room's tail (heard after them, on the audio thread); each block "
                "started at its time, as the sound card asks.\n\n",
                PARALLEL_SOURCES, PARALLEL_PATHS);
    std::printf("| Threads | Helpers between blocks | Median (us) | p99 (us) | Share of the block (median / p99) | "
                "Faster than one thread |\n|---|---|---|---|---|---|\n");
    double alone = 0.0;
    for (const double spin : SPINS)
        for (const std::size_t helpers : HELPERS)
        {
            if (helpers == 0 && spin > 0.0)
                continue;
            RealtimeWorkers workers(helpers, spin);
            const CostStats cost = scene_cost(designer, PARALLEL_SOURCES, PARALLEL_PATHS, REFERENCE_BLOCK,
                                              helpers > 0 ? &workers : nullptr, true);
            if (helpers == 0)
                alone = cost.median;
            std::printf("| %zu | %s | %.1f | %.1f | %.2f %% / %.2f %% | x %.2f |\n", helpers + 1,
                        helpers == 0 ? "-" : (spin > 0.0 ? "spinning" : "asleep"), us(cost.median), us(cost.p99),
                        share(cost.median, REFERENCE_BLOCK, rate), share(cost.p99, REFERENCE_BLOCK, rate),
                        alone / cost.median);
        }
}

// the most paths of the probe's scenes, all sources together
std::size_t probe_paths()
{
    std::size_t most = 0;
    for (const auto& [sources, paths] : budget::PROBE_SCENES)
        most = std::max(most, sources * paths);
    return most;
}

void print_model(const SceneDesigner& designer)
{
    const double rate = designer.sample_rate();
    std::printf("\n### The cost network (%.1f kHz, block of %d, one thread)\n\n", rate / 1e3, REFERENCE_BLOCK);
    std::vector<CostCase> small{scene_case(designer, 0, 1, REFERENCE_BLOCK)};
    for (const auto& [sources, paths] : budget::PROBE_SCENES)
        small.push_back(scene_case(designer, sources, paths, REFERENCE_BLOCK));
    const CostModel model = CostNetwork::solve(small);
    std::printf("Solved from %zu small scenes (the tail alone; up to %zu paths in all), per sample: tail %.1f ns "
                "(+/- %.1f %%), source %.2f ns (+/- %.0f %%), path %.2f ns (+/- %.1f %%).\n\n",
                small.size(), probe_paths(), model.tail.value * 1e9, 100.0 * model.tail.spread,
                model.source.value * 1e9, 100.0 * model.source.spread, model.path.value * 1e9,
                100.0 * model.path.spread);
    std::printf("| Larger scene | Measured (us) | Predicted (us) | Error | Residual (sigmas) |\n"
                "|---|---|---|---|---|\n");
    std::vector<double> residuals;
    for (const auto& [sources, paths] : MODEL_LARGE)
    {
        const CostCase large = scene_case(designer, sources, paths, REFERENCE_BLOCK);
        const Measured predicted = CostNetwork::predict(model, sources, paths, REFERENCE_BLOCK);
        residuals.push_back(CostNetwork::residual(model, large));
        std::printf("| %zu x %zu paths | %.1f | %.1f | %+.1f %% | %+.1f |\n", sources, paths, us(large.cost.median),
                    us(predicted.value), 100.0 * (large.cost.median / predicted.value - 1.0), residuals.back());
    }
    const grm::discover::HiddenNode verdict = grm::discover::hidden_node(residuals);
    std::printf("\nhidden_node on the %zu larger scenes: %s (mean residual %+.1f sigmas, t = %.1f).\n", verdict.rows,
                verdict.needed ? "a node is missing" : "nothing is missing", verdict.value, verdict.t);
}

// the start-up probe's costs on each of PROBE_THREADS, and the paths they afford
std::vector<MachineCosts> print_probe(const SceneDesigner& designer)
{
    std::printf("\n### The start-up probe (%.1f kHz, block of %d)\n\n", designer.sample_rate() / 1e3,
                REFERENCE_BLOCK);
    std::printf("| Threads | Probe (ms) | Tail (ns / sample) | Path (ns / sample) | Margin (p99 / median) | "
                "Threads' efficiency |\n|---|---|---|---|---|---|\n");
    std::vector<MachineCosts> measured;
    for (const std::size_t threads : PROBE_THREADS)
    {
        const auto start = std::chrono::steady_clock::now();
        measured.push_back(CostProbe::measure(designer, REFERENCE_BLOCK, threads));
        const MachineCosts& costs = measured.back();
        const double took = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
        std::printf("| %zu | %.0f | %.1f | %.2f | %.2f | %.2f |\n", threads, ms(took), costs.model.tail.value * 1e9,
                    costs.model.path.value * 1e9, costs.margin, costs.efficiency);
    }

    // what the scene affords with these costs: as many images per source as the room has, sharing alike
    std::printf("\n#### The paths this machine affords (half of each block to the scene)\n\n");
    std::printf("| Threads | 1 source | 4 sources | 8 sources | 16 sources |\n|---|---|---|---|---|\n");
    std::vector<double> images(designer.max_paths());
    for (std::size_t i = 0; i < images.size(); ++i)
        images[i] = 1.0 / static_cast<double>(i + 1);
    for (const MachineCosts& costs : measured)
    {
        std::printf("| %zu |", costs.threads);
        for (const std::size_t sources : AFFORDED_SOURCES)
        {
            const std::vector<std::size_t> counts = afforded(std::vector(sources, images), costs);
            std::size_t paths = 0;
            for (const std::size_t n : counts)
                paths += n;
            std::printf(" %zu (%zu each) |", paths, paths / sources);
        }
        std::printf("\n");
    }
    return measured;
}

// the hand pan from its ten points (ticket 23), in front of the listener where the probe puts its source
void print_hand_pans(const SceneDesigner& designer, const std::vector<MachineCosts>& measured)
{
    const double rate = designer.sample_rate();
    std::printf("\n### The hand pan from its points (%.1f kHz, block of %d)\n\n", rate / 1e3, REFERENCE_BLOCK);
    std::printf("| Engine output | Median (us) | p99 (us) | Share of the block (median / p99) |\n|---|---|---|---|\n");
    const std::pair<const char*, handpan::EngineOutput> outputs[] = {
        {"one channel", handpan::EngineOutput::mono}, {"ten points", handpan::EngineOutput::points}};
    for (const auto& [name, output] : outputs)
    {
        const CostStats cost = hand_pan_cost(rate, REFERENCE_BLOCK, output);
        std::printf("| %s | %.1f | %.1f | %.2f %% / %.2f %% |\n", name, us(cost.median), us(cost.p99),
                    share(cost.median, REFERENCE_BLOCK, rate), share(cost.p99, REFERENCE_BLOCK, rate));
    }

    // the energies of each point's images, the hand pan where the probe puts its source, its player facing the
    // listener; several hand pans counted as many copies of it (their images alike)
    const handpan::HandpanModel model = d_kurd(rate);
    const auto omni = std::make_shared<const Omnidirectional>();
    InstrumentPlacement pan{SOURCE, {}};
    for (const Pose& point :
         handpan::ShellLayout::points(model.sound(), {handpan::D_KURD.begin(), handpan::D_KURD.end()}))
        pan.points.push_back({point, omni});
    std::vector<SourcePlacement> points;
    InstrumentPoints::place(pan, points);
    std::vector<std::vector<double>> one_pan;
    for (const SourcePlacement& point : points)
        one_pan.push_back(designer.energies(designer.images(point.pose, LISTENER), point.pose, *omni, LISTENER));

    std::printf("\n#### The paths hand pans get (half of each block to the scene, the probe's costs)\n\n");
    std::printf("| Threads |");
    for (const std::size_t pans : AFFORDED_HAND_PANS)
        std::printf(" %zu hand pan%s |", pans, pans > 1 ? "s" : "");
    std::printf("\n|---|");
    for (std::size_t i = 0; i < AFFORDED_HAND_PANS.size(); ++i)
        std::printf("---|");
    std::printf("\n");
    for (const MachineCosts& costs : measured)
    {
        std::printf("| %zu |", costs.threads);
        for (const std::size_t pans : AFFORDED_HAND_PANS)
        {
            std::vector<std::vector<double>> scene;
            for (std::size_t p = 0; p < pans; ++p)
                scene.insert(scene.end(), one_pan.begin(), one_pan.end());
            const std::vector<std::size_t> counts = afforded(scene, costs);
            std::size_t paths = 0, fewest = SceneDesigner::EVERY_IMAGE, most = 0;
            for (const std::size_t n : counts)
            {
                paths += n;
                fewest = std::min(fewest, n);
                most = std::max(most, n);
            }
            std::printf(" %zu (%zu to %zu a point) |", paths, fewest, most);
        }
        std::printf("\n");
    }

    std::printf("\n#### The same paths, shared by fewer sources (%zu threads, each block at its time)\n\n",
                GRAIN_HELPERS + 1);
    std::printf("| Sources x paths | Median (us) | p99 (us) | Share of the block (median / p99) |\n|---|---|---|---|\n");
    RealtimeWorkers workers(GRAIN_HELPERS, 0.0);
    for (const std::size_t sources : GRAIN_SOURCES)
    {
        const std::size_t paths = GRAIN_PATHS / sources;
        const CostStats cost = scene_cost(designer, sources, paths, REFERENCE_BLOCK, &workers, true);
        std::printf("| %zu x %zu | %.1f | %.1f | %.2f %% / %.2f %% |\n", sources, paths, us(cost.median),
                    us(cost.p99), share(cost.median, REFERENCE_BLOCK, rate), share(cost.p99, REFERENCE_BLOCK, rate));
    }
}

void print_solver(const HrirSet& head, const ShoeboxRoom& room, const AirConditions& air)
{
    std::printf("\n### The solver thread (%.1f kHz)\n\n", REFERENCE_RATE / 1e3);
    std::printf("| Design | Median (ms) | p99 (ms) |\n|---|---|---|\n");
    const CostStats designed = CostMeter::measure([&] { const SceneDesigner d(head, room, air, REFERENCE_RATE); }, 1,
                                                  5, 2.0);
    std::printf("| the room (tail network, shape, ears) | %.1f | %.1f |\n", ms(designed.median), ms(designed.p99));
    const SceneDesigner designer(head, room, air, REFERENCE_RATE);
    const Omnidirectional omni;
    const TailSendDesign::Gains radiated = designer.radiated(omni);
    for (const std::size_t paths : PATHS)
    {
        std::size_t heard = 0;
        const CostStats source = CostMeter::measure(
            [&] { heard = designer.source(SOURCE, omni, radiated, LISTENER, paths).paths.size(); }, 1, 5, 1.0);
        std::printf("| a source, %zu paths | %.2f | %.2f |\n", heard, ms(source.median), ms(source.p99));
    }
    // the energy of every image of a source, to share the scene's budget (scene/path_allocation.hpp)
    const std::vector<SourcePlacement> one{{SOURCE, std::make_shared<const Omnidirectional>()}};
    const CostStats ranked = CostMeter::measure([&] { designer.allocate(one, LISTENER, 64); }, 1, 5, 1.0);
    std::printf("| a source's images ranked by energy (%zu images) | %.2f | %.2f |\n",
                designer.images(SOURCE, LISTENER).size(), ms(ranked.median), ms(ranked.p99));
}
} // namespace

int main()
{
    try
    {
        const AirConditions air;
        const ShoeboxRoom room = test::finished(test::TEST_ROOM_SIZES[1], test::Finish::studio);
        std::printf("## Measured on this machine (%u hardware threads), Release\n",
                    std::thread::hardware_concurrency());
        std::printf("\nThe 8 m test studio, the KEMAR of SADIE II, the source and the listener where the start-up "
                    "probe puts them.\n");

        std::vector<HrirSet> heads;
        for (const double rate : RATES)
            heads.push_back(SofaReader::load(*HeadFiles(GRMS_SADIE2_DIR).at(ListenerHead::kemar, rate)));
        std::deque<SceneDesigner> designers; // built in place: a designer holds its head
        for (std::size_t i = 0; i < RATES.size(); ++i)
            designers.emplace_back(heads[i], room, air, RATES[i]);
        std::printf("\nThe bound on this room's images up to the mixing time, wherever source and listener stand: "
                    "%zu paths.\n",
                    designers[1].max_paths());

        print_rates(designers);
        print_blocks(designers[1]);
        print_cores(designers[1]);
        print_model(designers[1]);
        const std::vector<MachineCosts> measured = print_probe(designers[1]);
        print_hand_pans(designers[1], measured);
        print_solver(heads[1], room, air);
        return 0;
    }
    catch (const std::exception& e)
    {
        std::fprintf(stderr, "measure_budget: %s\n", e.what());
        return 1;
    }
}
