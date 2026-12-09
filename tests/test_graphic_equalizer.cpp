// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The graphic equalizer meets its command gains: within 1 dB for +-12 dB zigzags (Valimaki & Liski 2017's
// specification), within 0.1 dB for a gentle slope; every delay of every test room's network loses what its length
// takes of the room's reverberation time, -60 L / (fs T60) dB [JC91] (L with its loss filter's group delay), within 5 %
// (so within 5 % of T60) over each band, within 10 % on a fine grid inside it; no delay's loop gain reaches the
// stability ceiling. Ported from GRM Monolith.
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <string>

#include "constants/room_tail.hpp"
#include "models/air_conditions.hpp"
#include "modules/reverb/absorption_filter.hpp"
#include "modules/reverb/graphic_equalizer_design.hpp"
#include "scene/room/room_acoustics.hpp"
#include "scene/room/tail_losses.hpp"
#include "scene/room/tail_network_design.hpp"
#include "support/test_report.hpp"
#include "support/test_rooms.hpp"

using namespace grms;

namespace
{
constexpr double RATE = 48000.0;
constexpr double MAX_EXTREME_ERROR_DB = 1.0;
constexpr double MAX_GENTLE_ERROR_DB = 0.1;
// the published absorptions are octave means: a room's T60 is known per octave, its shape inside an octave is only the
// interpolation's (a corner where a material's coefficient starts rising: 6-7 % at 125 Hz in the dead rooms, out of
// reach of one band filter per octave). Each band's mean loss is held to 5 % (Monolith's criterion, so 5 % of T60,
// the just noticeable difference ISO 3382-1 Table A.1 gives for the early decay time), every point to 10 %
constexpr double MAX_BAND_ERROR = 0.05;
constexpr double MAX_POINT_ERROR = 0.10;
constexpr int GRID_STEPS = 4; // a third of an octave either side of each centre, in steps

double worst_at_centres(const GraphicEqualizerDesign::BandGains& target)
{
    const auto sections = GraphicEqualizerDesign::design(target, RATE);
    double worst = 0.0;
    for (std::size_t b = 0; b < room_tail::BANDS; ++b)
    {
        const double response = GraphicEqualizerDesign::response_db(sections, room_tail::BAND_CENTRES[b], RATE);
        worst = std::max(worst, std::fabs(response - target[b]));
    }
    return worst;
}
} // namespace

int main()
{
    test::TestReport report("graphic_equalizer");

    const double zigzag = worst_at_centres({12, -12, 12, -12, 12, -12, 12, -12, 12, -12});
    report.expect(zigzag <= MAX_EXTREME_ERROR_DB,
                  "a +-12 dB zigzag is met within 1 dB at every centre (worst " + std::to_string(zigzag) + " dB)");
    const double gentle = worst_at_centres({0.3, 0.3, 0.3, 0.3, 0.3, 0.2, 0.1, -0.2, -0.6, -1.0});
    report.expect(gentle <= MAX_GENTLE_ERROR_DB,
                  "a gentle slope is met within 0.1 dB at every centre (worst " + std::to_string(gentle) + " dB)");

    const AirConditions air;
    for (const test::TestRoom& test_room : test::test_rooms(true))
    {
        const RoomAcoustics acoustics(test_room.room, air);
        const TailNetwork network = TailNetworkDesign::design(acoustics, RATE);
        double worst_point = 0.0, worst_band = 0.0, worst_at = 0.0, highest_peak = -1e9;
        for (std::size_t d = 0; d < 2 * room_tail::LINES; ++d)
        {
            const std::size_t i = d % room_tail::LINES;
            const bool line = d < room_tail::LINES;
            const int length = line ? network.line_lengths[i] : network.decay_lengths[i];
            const AbsorptionSettings& loss = line ? network.losses[i] : network.decay_losses[i];
            highest_peak = std::max(highest_peak, TailLosses::peak_db(loss, RATE));
            for (const double centre : room_tail::BAND_CENTRES)
            {
                double ratio_sum = 0.0, points = 0.0;
                for (int k = -GRID_STEPS; k <= GRID_STEPS; ++k)
                {
                    const double f = centre * std::pow(2.0, k / (3.0 * GRID_STEPS));
                    if (f > room_tail::BAND_CENTRES.back()) // beyond hearing, the air's law extrapolated
                        continue;
                    const double pass = length + AbsorptionFilter::group_delay(loss.pole, loss.eq, f, RATE);
                    const double wanted = -60.0 * pass / (RATE * acoustics.reverb_time(f));
                    const double actual =
                        20.0 * std::log10(loss.gain) + AbsorptionFilter::response_db(loss.pole, loss.eq, f, RATE);
                    ratio_sum += actual / wanted;
                    points += 1.0;
                    worst_point = std::max(worst_point, std::fabs(actual / wanted - 1.0));
                }
                if (std::fabs(ratio_sum / points - 1.0) > worst_band)
                {
                    worst_band = std::fabs(ratio_sum / points - 1.0);
                    worst_at = centre;
                }
            }
        }
        report.expect(worst_band <= MAX_BAND_ERROR,
                      test_room.name + ": every delay loses what its length takes within 5 % over each band (worst " +
                          std::to_string(100.0 * worst_band) + " % at " + std::to_string(static_cast<int>(worst_at)) +
                          " Hz)");
        report.expect(worst_point <= MAX_POINT_ERROR, test_room.name + ": and within 10 % at every point (worst " +
                                                          std::to_string(100.0 * worst_point) + " %)");
        report.expect(highest_peak <= room_tail::MAX_LOOP_GAIN_DB + 1e-9,
                      test_room.name + ": no delay's loop gain above " + std::to_string(room_tail::MAX_LOOP_GAIN_DB) +
                          " dB (highest " + std::to_string(highest_peak) + ")");
    }
    return report.finish();
}
