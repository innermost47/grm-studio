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
