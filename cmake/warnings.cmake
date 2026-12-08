# SPDX-License-Identifier: AGPL-3.0-or-later
# Copyright (C) 2026 Anthony Charretier
#
# The warnings every target of the studio compiles with, as errors: linked privately by each executable.
add_library(grms_warnings INTERFACE)
if(MSVC)
    target_compile_options(grms_warnings INTERFACE /W4 /WX /permissive- /utf-8)
else()
    target_compile_options(grms_warnings INTERFACE -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Werror)
endif()
