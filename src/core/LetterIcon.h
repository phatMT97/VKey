// VKey - Icons made of the letters V, E and T
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <windows.h>

#include "LetterShapes.h"

namespace NextKey {

/// Whether icons lie on a dark taskbar. That can differ from the theme of the apps.
[[nodiscard]] bool IsTaskbarDark() noexcept;

/// An icon of `size` × `size` pixels, or null. The caller destroys it.
[[nodiscard]] HICON CreateLetterIcon(IconLetter letter, int size, LetterColors colors) noexcept;

}  // namespace NextKey
