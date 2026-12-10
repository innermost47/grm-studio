// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The sympathy of the room's instruments through its air (session/sympathy/air_sympathy.hpp). The rate one mode drives
// another is the compact source's pressure pushing the other's radiating area, its phase the sound's travel; only the
// pairs between two instruments that drive each other audibly are kept. The exchange does not depend on the stretches
// it is applied over: every sample, every block of 128 or 1024, two tuned modes drive each other as tanh(kappa t).
// No mode of a hand pan loses more to the air than it decays in all. Two D Kurd 0.7 m apart, their dings both tuned to
// D3: the first's struck, the second's grows as |kappa| t; the Kurd's B flat 3 hardly moves a Celtic's ding.
#include <cmath>
#include <complex>
#include <cstddef>
#include <memory>
#include <numbers>
#include <string>
#include <vector>

#include "constants/handpan/scales.hpp"
#include "constants/handpan/sound.hpp"
#include "models/air_conditions.hpp"
#include "models/handpan/solve_request.hpp"
#include "models/instrument_placement.hpp"
#include "models/modal_mode.hpp"
#include "models/resonance.hpp"
#include "models/scale.hpp"
#include "modules/propagation/air_density.hpp"
#include "modules/propagation/sound_speed.hpp"
#include "modules/resonators/modal_bank.hpp"
#include "modules/resonators/modal_mode_design.hpp"
#include "session/instrument_voice.hpp"
#include "session/sympathy/air_sympathy.hpp"
#include "session/voices/handpan_voice.hpp"
#include "support/test_report.hpp"

using namespace grms;

namespace
{
constexpr double RATE = 48000.0;
constexpr double FREQUENCY = 147.0; // Hz: a D3 ding
constexpr double T60 = 4.0;         // s
constexpr double AREA = 0.008;      // m2
constexpr double MASS = 0.06;       // kg
constexpr double DISTANCE = 0.7;    // m

// one mode, alone at the origin of its instrument
class OneMode final : public InstrumentVoice
{
public:
    explicit OneMode(const ModalMode& mode) { modes_[0] = mode; }

    std::vector<SourcePlacement> points() const override { return {SourcePlacement{}}; }
    int max_points() const override { return 1; }
    int update() override { return 1; }
    std::complex<double> resonance(std::size_t index) const override
    {
        return index == 0 ? bank_.state(0) : std::complex<double>{};
    }
    void excite(std::size_t index, std::complex<double> change) override
    {
        if (index == 0)
            bank_.add(0, change);
    }
    void render(float* const*, int count) override
    {
        for (int n = 0; n < count; ++n)
            bank_.step(modes_);
    }
    void silence() override { bank_.silence(); }

    void kick(double velocity) { bank_.kick(0, velocity); }
    double amplitude() const { return bank_.amplitude(0); }

private:
    std::array<ModalMode, 1> modes_{};
    ModalBank<1> bank_;
};

Resonance resonance_of(const ModalMode& mode)
{
    return {0, 0, mode.angular_frequency, mode.decay_rate, AREA, MASS};
}

// the second mode's amplitude after `seconds`, the first kicked to 1 m/s, the exchange applied every `stretch` samples
double driven(const SympathyDesign& design, const ModalMode& mode, double seconds, int stretch)
{
    OneMode first(mode), second(mode);
    first.kick(1.0);
    std::vector<InstrumentVoice*> voices{&first, &second};
    const auto samples = static_cast<int>(seconds * RATE);
    for (int done = 0; done < samples; done += stretch)
    {
        const int n = std::min(stretch, samples - done);
        first.render(nullptr, n);
        second.render(nullptr, n);
        AirSympathy::exchange(design, voices, n / RATE);
    }
    return second.amplitude() / first.amplitude();
}

double decibels(double ratio) { return 20.0 * std::log10(ratio); }
} // namespace

int main()
{
    test::TestReport report("air_sympathy");
    const AirConditions air;
    const double density = AirDensity::of(air), c = SoundSpeed::of(air);
    const ModalMode mode = design_modal_mode(FREQUENCY, T60, RATE);
    const Resonance r = resonance_of(mode);

    const std::complex<double> kappa = AirSympathy::rate(r, r, DISTANCE, density, c);
    const double w = 2.0 * std::numbers::pi * FREQUENCY;
    const double size = w * density * AREA * AREA / (8.0 * std::numbers::pi * DISTANCE * MASS);
    report.expect(std::fabs(std::abs(kappa) - size) < 1e-12 * size &&
                      std::fabs(std::remainder(std::arg(kappa) - (std::numbers::pi / 2.0 - w * DISTANCE / c),
                                               2.0 * std::numbers::pi)) < 1e-9,
                  "kappa = i w rho S S / (8 pi r M) exp(-i w r / c): " + std::to_string(std::abs(kappa)) + " /s");

    const std::vector<InstrumentPlacement> two{{Pose{}, {SourcePlacement{}}},
                                               {Pose{{DISTANCE, 0.0, 0.0}}, {SourcePlacement{}}}};
    const ModalMode far = design_modal_mode(10.0 * FREQUENCY, T60, RATE);
    const std::vector<std::vector<Resonance>> modes{{r, {0, 1, far.angular_frequency, far.decay_rate, AREA, MASS}},
                                                    {r}};
    const SympathyDesign design = AirSympathy::design(two, modes, density, c);
    report.expect(design.couplings.size() == 1 && design.couplings[0].index_a == 0 &&
                      design.couplings[0].instrument_b == 1,
                  "kept: the tuned pair between the two instruments; not a mode far from it, nothing within one");

    const double seconds = 1.0;
    const double every_sample = driven(design, mode, seconds, 1);
    // two tuned modes driving each other: z2 / z1 = tanh(kappa t), |kappa| t while it is small
    const double exact = std::abs(std::tanh(kappa * seconds));
    report.expect(std::fabs(every_sample / exact - 1.0) < 1e-4,
                  "tuned: the driven mode grows as |tanh(kappa t)|: " + std::to_string(decibels(every_sample)) + " dB at 1 s");
    const double blocks = driven(design, mode, seconds, 128), long_blocks = driven(design, mode, seconds, 1024);
    report.expect(std::fabs(blocks / every_sample - 1.0) < 1e-6 && std::fabs(long_blocks / every_sample - 1.0) < 1e-6,
                  "the same applied every 128 or 1024 samples");

    // ---- two hand pans, two instruments (each its own draw of overtones), 0.7 m apart
    const auto pan = [](const auto& notes, unsigned seed) {
        auto voice = std::make_unique<HandpanVoice>();
        handpan::SolveRequest request;
        request.settings.notes.assign(notes.begin(), notes.end());
        request.settings.instrument_seed = seed;
        request.sample_rate = RATE;
        voice->request(request);
        voice->wait_idle();
        voice->update();
        return voice;
    };
    const auto kurd_notes = handpan::D_KURD;
    const auto celtic_notes = notes_of<handpan::SCALE_NOTES>(handpan::SCALES[1]);
    const std::unique_ptr<HandpanVoice> kurd = pan(kurd_notes, 1), twin = pan(kurd_notes, 2),
                                        celtic = pan(celtic_notes, 3);

    bool radiates_less = true;
    std::size_t held = 0;
    for (const Resonance& m : kurd->resonances())
    {
        radiates_less = radiates_less && AirSympathy::radiation_decay(m, density, c) <= m.decay_rate * (1.0 + 1e-12);
        held += AirSympathy::radiating_area(m, density, c) < m.radiating_area ? 1 : 0;
    }
    report.expect(radiates_less && held > 0 && held < kurd->resonances().size(),
                  "no mode of the hand pan loses more to the air than it decays in all (" + std::to_string(held) +
                      " of " + std::to_string(kurd->resonances().size()) + " held to it)");

    // the first's field `field` struck: the second's ding against it, 2 s later
    const auto sings = [&](HandpanVoice& first, HandpanVoice& second, std::size_t field, std::complex<double>* rate) {
        const std::vector<InstrumentPlacement> placed{{Pose{}, first.points()},
                                                      {Pose{{0.0, -DISTANCE, 0.0}}, second.points()}};
        const std::vector<std::vector<Resonance>> resonances{first.resonances(), second.resonances()};
        const SympathyDesign pans = AirSympathy::design(placed, resonances, density, c);
        const std::size_t struck = field * handpan::FIELD_MODE_COUNT;
        for (const AirCoupling& k : pans.couplings)
            if (rate != nullptr && k.index_a == struck && k.index_b == 0)
                *rate = k.to_b;
        first.silence();
        second.silence();
        first.engine().strike(first.sound()->fields[field].note, 100);
        std::vector<InstrumentVoice*> voices{&first, &second};
        std::vector<std::vector<float>> out(handpan::MAX_FIELDS + 1, std::vector<float>(128));
        std::vector<float*> at;
        for (auto& o : out)
            at.push_back(o.data());
        for (int b = 0; b < static_cast<int>(2.0 * RATE / 128); ++b)
        {
            first.render(at.data(), 128);
            second.render(at.data(), 128);
            AirSympathy::exchange(pans, voices, 128 / RATE);
        }
        return std::abs(second.resonance(0)) / std::abs(first.resonance(struck));
    };
    // the two dings tuned on a strobe tuner, the same D3: the second grows as |kappa| t, its own shell spreading a
    // little of it to its other fields
    std::complex<double> ding_rate{};
    const double unison = sings(*kurd, *twin, 0, &ding_rate);
    const double expected = std::abs(ding_rate) * 2.0;
    report.expect(std::fabs(decibels(unison / expected)) < 1.0,
                  "two D Kurd, the first's ding struck: the second's sings " + std::to_string(decibels(unison)) +
                      " dB below it after 2 s, |kappa| t = " + std::to_string(decibels(expected)) + " dB");
    // B flat 3, a note the Celtic has no field near: its ding hardly moves
    const double apart = sings(*kurd, *celtic, 2, nullptr);
    report.expect(apart < 0.01 * unison,
                  "the Kurd's B flat 3 struck: the Celtic's ding " + std::to_string(decibels(apart)) + " dB below it");
    return report.finish();
}
