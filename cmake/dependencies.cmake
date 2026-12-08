# SPDX-License-Identifier: AGPL-3.0-or-later
# Copyright (C) 2026 Anthony Charretier
#
# Third-party code, each one at a fixed version and fetched at configure time. Their headers are SYSTEM: the
# studio's strict warnings apply to its own code only.
include(FetchContent)

# The GRM engine (AGPL-3.0-or-later), pinned to a release tag, never to a moving branch
FetchContent_Declare(cppgrm
    GIT_REPOSITORY https://github.com/innermost47/cppgrm.git
    GIT_TAG        v0.1.2
    GIT_SHALLOW    ON
    SYSTEM)
FetchContent_MakeAvailable(cppgrm)
