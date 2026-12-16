// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The icons of the interface (their files: constants/ui/icons.hpp). COUNT closes the list.
#pragma once

namespace grms::ui
{
enum class Icon
{
    play,
    stop,
    record,
    loop,
    metronome,
    settings,
    close,
    open,
    save,
    caret_down,
    pause,
    add,
    duplicate,
    remove,
    edit,
    menu,
    fold,   // a card folded to its narrow view
    unfold, // and opened again
    COUNT
};
} // namespace grms::ui
