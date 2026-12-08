# SPDX-License-Identifier: AGPL-3.0-or-later
# Copyright (C) 2026 Anthony Charretier
grms_add_test(test_scaffold grm_engine_solves)
grms_add_test(test_measured measured_and_networks)
grms_add_test(test_mailbox mailbox)
grms_add_test(test_solver_worker solver_worker)
grms_add_test(test_generated_header generated_header)
grms_add_test(test_build_solver build_solver)
grms_add_build_solver(solve_test_network SOURCE solve_test_network.cpp HEADER solved_test_network.hpp
    CONSUMER test_build_solver)
grms_add_test(test_wav wav_files)
grms_add_test(test_offline_renderer offline_renderer)
grms_add_test(test_level_meter level_meter)
grms_add_test(test_spectrum_probe spectrum_probe)
grms_add_test(test_constants_materials constants_materials)

# GRM Hand Pan v0.2.3: every module the studio took from it, compared bit for bit
include(handpan_reference)
grms_add_test(test_reference_constants reference_constants WITH grmh_reference)
grms_add_test(test_reference_biquad reference_biquad WITH grmh_reference)
grms_add_test(test_reference_radiation reference_radiation WITH grmh_reference)
grms_add_test(test_reference_helmholtz reference_helmholtz WITH grmh_reference)
grms_add_test(test_reference_couplings reference_couplings WITH grmh_reference)
grms_add_test(test_reference_modal_bank reference_modal_bank WITH grmh_reference)
