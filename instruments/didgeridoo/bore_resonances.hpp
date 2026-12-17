// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The didgeridoo's bore as the air of the room meets it (models/resonance.hpp, session/sympathy/air_sympathy.hpp):
// each free mode at its open end, which radiates its flow. The air pushes a mode through the area it radiates with,
// M dv/dt = S p; only S^2 / M matters, the mode's acoustic mass at the open end m = M / S^2, as dU/dt = p / m.
//
// That mass is not chosen: the bore's model gives it. Near its pole a mode is a resonator whose energy at the lips is
// E = |p_L|^2 / (4 |r_in|) (a parallel resonance of input residue r_in = 1 / 2C, E = C |p_L|^2 / 2), and whose flow out
// of the open end is |U| = |r_rad / r_in| |p_L| (one pole of both the input impedance and the transfer, residues r_in
// and r_rad). Its kinetic energy at the open end, E = m |U|^2 / 2, gives
//     m = |r_in| / (2 |r_rad|^2).
// For a lossless cylinder open at its end, Z_in = j Z0 tan kL [F06] Eq. (3) and U_out / U_in = 1 / cos kL give
// r_in = rho c^2 / (S L) and |r_rad| = c / L: m = rho L / (2 S), M = rho S L / 2, the column's air with its standing
// wave's sin^2 averaged over its length, as its energy says directly (tests/test_bore_resonances.cpp). The air's own
// drain on a mode, rho w^2 S^2 / (8 pi c M), is then the radiation of a monopole of flow U: it stays within the decay
// the bore's model gives each mode, walls and radiation together. S is the open end's area; the mode's state there is
// its flow over S, a velocity like a plate's.
#pragma once

#include <complex>
#include <cstddef>
#include <vector>

#include "instruments/didgeridoo/didgeridoo_layout.hpp"
#include "models/didgeridoo/didgeridoo_model.hpp"
#include "models/resonance.hpp"

namespace grms::didgeridoo
{
class BoreResonances
{
public:
    // the free modes of the bore of `model`, each at the open end, numbered as the bore's poles
    static std::vector<Resonance> of(const DidgeridooModel& model)
    {
        std::vector<Resonance> modes;
        const ModalResponse& input = model.bore.input;
        for (std::size_t n = 0; n < input.poles.size(); ++n)
        {
            const double mass = acoustic_mass(input.residues[n], model.bore.radiated.residues[n]);
            if (mass <= 0.0)
                continue;
            modes.push_back({static_cast<std::size_t>(DidgeridooLayout::OPEN_END), n, input.poles[n].imag(),
                             -input.poles[n].real(), model.end_area, mass * model.end_area * model.end_area});
        }
        return modes;
    }

    // a mode's acoustic mass at the open end (kg/m4) from its input and transfer residues; 0 when it sends nothing out
    static double acoustic_mass(std::complex<double> input, std::complex<double> radiated)
    {
        const double out = std::norm(radiated);
        return out > 0.0 ? std::abs(input) / (2.0 * out) : 0.0;
    }
};
} // namespace grms::didgeridoo
