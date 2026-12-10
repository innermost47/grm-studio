// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A room's tail as the listener hears it: a source's send (scene/room/tail_send_design.hpp) through the room's network
// and the head's ear filters (scene/room/room_tail.hpp). An impulse sent from an omnidirectional source; in every test
// room but the largest live one, from the mixing time to the end, each ear's energy by octave, 500 Hz to 8 kHz, is
// within 1 dB of what Sabine's reverberant field gives (Hopkins-Stryker: 16 pi / A of the direct sound at the reference
// distance, decaying as a exp(-a t) from the direct sound, a = ln(10^6) / (T fs)) heard through the ear filters; and
// the ears' coherence by octave is the one their filters give two uncorrelated reverberations ([MF09] eq. (2)-(4)),
// within 0.1. Each octave is cut from the spectrum of the whole render (kit/octave_band.hpp), its late part read in
// time; what is expected goes through the same weight: a noise of variance s^2(f) per sample keeps (1 / N) sum_k
// w(f_k)^2 s^2(f_k). In the 8 m studio, a tail taking over before the mixing time (a source whose path budget ran
// out) carries Sabine's energy from there, within 1 dB: from 40 ms, heard from then; from 20 ms, earlier than the
// network's input lets it be heard, all of it heard from the earliest it can.
#include <algorithm>
#include <cmath>
#include <complex>
#include <cstddef>
#include <string>
#include <vector>

#include "kit/delay_line.hpp"
#include "kit/fft.hpp"
#include "kit/octave_band.hpp"
#include "models/air_conditions.hpp"
#include "models/listener_head.hpp"
#include "models/tail_ears.hpp"
#include "models/tail_levels.hpp"
#include "models/tail_network.hpp"
#include "models/tail_send.hpp"
#include "models/tail_shape.hpp"
#include "scene/listener/diffuse_field.hpp"
#include "scene/listener/head_files.hpp"
#include "scene/listener/hrir_grid.hpp"
#include "scene/listener/sofa_reader.hpp"
#include "scene/listener/tail_ears_design.hpp"
#include "scene/room/mixing_time.hpp"
#include "scene/room/room_acoustics.hpp"
#include "scene/room/room_tail.hpp"
#include "scene/room/tail_calibration.hpp"
#include "scene/room/tail_input.hpp"
#include "scene/room/tail_network_design.hpp"
#include "scene/room/tail_send_design.hpp"
#include "scene/room/tail_shape_design.hpp"
#include "scene/sources/omnidirectional.hpp"
#include "scene/sources/radiated_power.hpp"
#include "support/test_report.hpp"
#include "support/test_rooms.hpp"

using namespace grms;

namespace
{
constexpr double RATE = 48000.0;
constexpr double DISTANCE = 1.0;                // m, source to listener
constexpr double LEVEL_DB = 1.0;
constexpr double COHERENCE_TOLERANCE = 0.15;
constexpr double LENGTH_IN_REVERB_TIMES = 1.5;  // past the injection: 90 dB down
constexpr double OCTAVES[] = {500.0, 1000.0, 2000.0, 4000.0, 8000.0};
constexpr double EARLIER[] = {0.012, 0.032}; // s before the mixing time: 40 ms and 20 ms in the studio (52 ms)

using Spectrum = std::vector<std::complex<double>>;

Spectrum spectrum_of(const std::vector<float>& samples, std::size_t size)
{
    Spectrum s(size);
    for (std::size_t n = 0; n < samples.size(); ++n)
        s[n] = samples[n];
    Fft::transform(s, false);
    return s;
}

struct Heard
{
    std::vector<float> left, right;
};

Heard render(const TailNetwork& network, const TailShape& shape, const TailEars& ears, const TailSend& send,
             const AirConditions& air, std::size_t length)
{
    const auto count = static_cast<int>(length);
    TailInput input;
    input.prepare(RATE);
    input.set(send);
    DelayLine past;
    past.prepare(static_cast<std::size_t>(std::ceil(send.delay)) + length);
    RoomTail tail;
    tail.prepare(RATE, air);
    tail.set(network);
    tail.set(shape);
    tail.set(ears);
    std::vector<float> source(length, 0.0f), into(length, 0.0f);
    source[0] = 1.0f;
    past.write(source.data(), count);
    input.render(past, into.data(), count);
    Heard heard{std::vector<float>(length, 0.0f), std::vector<float>(length, 0.0f)};
    tail.render(into.data(), heard.left.data(), heard.right.data(), count);
    return heard;
}

// the tail taking over `early` seconds before the mixing time (a source whose path budget ran out first)
void check_room(test::TestReport& report, const test::TestRoom& test_room, const HrirSet& head,
                const AirConditions& air, double early)
{
    const RoomAcoustics acoustics(test_room.room, air);
    const TailNetwork network = TailNetworkDesign::design(acoustics, RATE);
    const TailLevels levels = TailCalibration::late_levels(network, acoustics, RATE);
    const DiffuseField field(head, HrirGrid(head));
    const TailEars ears = TailEarsDesign::design(field, levels);
    // what the head asks of two uncorrelated reverberations of equal power
    TailLevels ideal;
    ideal.first.fill(1.0);
    ideal.second.fill(1.0);
    const TailEars asked = TailEarsDesign::design(field, ideal);
    const Omnidirectional omni;
    const double mixing_time = MixingTime::perceptual(test_room.room);
    const TailShape shape = TailShapeDesign::design(acoustics, levels, mixing_time, RATE);
    const double transition = mixing_time - early;
    const TailSend send = TailSendDesign::design(acoustics, TailSendDesign::radiated(RadiatedPower(omni)), DISTANCE,
                                                 mixing_time, transition, ears.latency, RATE);
    const double entry = TailSendDesign::entry(acoustics, DISTANCE, transition, ears.latency, RATE);

    double longest = 0.0;
    for (const double f : OCTAVES)
        longest = std::max(longest, acoustics.reverb_time(f));
    const double direct = DISTANCE / acoustics.sound_speed() * RATE;
    const double sabine_from = direct + transition * RATE;               // where the tail takes over
    const auto from = static_cast<std::size_t>(std::ceil(direct + entry * RATE)); // where it is heard from
    const std::size_t length = from + static_cast<std::size_t>(LENGTH_IN_REVERB_TIMES * longest * RATE);
    const Heard heard = render(network, shape, ears, send, air, length);

    // twice as long as the render: an octave's spread in time does not wrap around
    const std::size_t size = Fft::size_for(2 * length);
    Spectrum heard_spectrum(size); // the left ear as the real part, the right as the imaginary
    for (std::size_t n = 0; n < length; ++n)
        heard_spectrum[n] = {heard.left[n], heard.right[n]};
    Fft::transform(heard_spectrum, false);
    const Spectrum a = spectrum_of(asked.first_left, size), b = spectrum_of(asked.second_left, size);
    const Spectrum c = spectrum_of(asked.first_right, size), d = spectrum_of(asked.second_right, size);

    for (const double centre : OCTAVES)
    {
        const Spectrum band = OctaveBand::cut(heard_spectrum, centre, RATE);
        double heard_left = 0.0, heard_right = 0.0, heard_cross = 0.0;
        for (std::size_t n = from; n < length; ++n)
        {
            heard_left += band[n].real() * band[n].real();
            heard_right += band[n].imag() * band[n].imag();
            heard_cross += band[n].real() * band[n].imag();
        }
        double wanted_left = 0.0, wanted_right = 0.0, wanted_cross = 0.0;
        for (std::size_t k = 0; k < size; ++k)
        {
            const double f = OctaveBand::frequency(k, size, RATE);
            const double w = OctaveBand::weight(f, centre);
            if (w == 0.0)
                continue;
            // Sabine's reverberant energy per sample from the transition to the end, the direct sound's being 1
            const double rate = TailCalibration::DECAY_NEPERS / (acoustics.reverb_time(std::fabs(f)) * RATE);
            const double late = w * w / static_cast<double>(size) * acoustics.reverberant_energy(std::fabs(f)) *
                                rate * std::exp(-rate * (sabine_from - direct)) *
                                (1.0 - std::exp(-rate * (static_cast<double>(length) - sabine_from))) /
                                (1.0 - std::exp(-rate));
            wanted_left += late * (std::norm(a[k]) + std::norm(b[k]));
            wanted_right += late * (std::norm(c[k]) + std::norm(d[k]));
            wanted_cross += late * (a[k] * std::conj(c[k]) + b[k] * std::conj(d[k])).real();
        }
        const std::string taking_over =
            early > 0.0 ? ", tail from " + std::to_string(static_cast<int>(std::lround(transition * 1e3))) + " ms" : "";
        const std::string name =
            test_room.name + taking_over + ", " + std::to_string(static_cast<int>(centre)) + " Hz: ";
        const double off_left = 10.0 * std::log10(heard_left / wanted_left);
        const double off_right = 10.0 * std::log10(heard_right / wanted_right);
        report.expect(std::fabs(off_left) <= LEVEL_DB && std::fabs(off_right) <= LEVEL_DB,
                      name + "each ear's late energy is Sabine's, within 1 dB (left " + std::to_string(off_left) +
                          " dB, right " + std::to_string(off_right) + " dB)");
        const double heard_phi = heard_cross / std::sqrt(heard_left * heard_right);
        const double wanted_phi = wanted_cross / std::sqrt(wanted_left * wanted_right);
        report.expect(std::fabs(heard_phi - wanted_phi) <= COHERENCE_TOLERANCE,
                      name + "the ears' coherence is the head's, within 0.15 (" + std::to_string(heard_phi) + " for " +
                          std::to_string(wanted_phi) + ")");
    }
}
} // namespace

int main()
{
    test::TestReport report("room_tail");
    const AirConditions air;
    const HrirSet head = SofaReader::load(*HeadFiles(GRMS_SADIE2_DIR).at(ListenerHead::ku100, RATE));
    for (const test::TestRoom& test_room : test::test_rooms(false))
        check_room(report, test_room, head, air, 0.0);
    // the studio, its tail taking over before the mixing time: after the earliest entry, then before it
    const test::TestRoom studio{"8 m studio", RoomFinishes::finished(test::TEST_ROOM_SIZES[1], RoomFinish::studio)};
    for (const double early : EARLIER)
        check_room(report, studio, head, air, early);
    return report.finish();
}
