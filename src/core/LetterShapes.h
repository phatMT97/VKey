// VKey - The letters V, E and T as VKey draws them
// SPDX-License-Identifier: GPL-3.0-only
//
// Every letter is a long stroke and a part in the accent color, with a gap
// between them, like the V of the logo. The tray icon, the floating icon and
// the taskbar input indicator all draw them from here.

#pragma once

#include <cstdint>
#include <vector>

namespace NextKey {

enum class IconLetter : uint8_t {
    V,  // Vietnamese
    E,  // English
    T,  // the focused app is typed into through TSF
};

/// Colors in COLORREF order (0x00BBGGRR), as in SystemConfig.
struct LetterColors {
    uint32_t body = 0;
    uint32_t accent = 0;

    bool operator==(const LetterColors&) const = default;
};

/// How much of a pixel the two parts of a letter cover, from 0 to 1.
struct LetterCoverage {
    float body = 0.0f;
    float accent = 0.0f;
};

/// The letter in a square of `size` pixels (16 at least), row by row. Its
/// straight edges lie between pixels, so a small icon stays sharp.
[[nodiscard]] std::vector<LetterCoverage> DrawLetter(IconLetter letter, int size);

/// The same with colors: 0xAARRGGBB, alpha not multiplied in.
[[nodiscard]] std::vector<uint32_t> PaintLetter(IconLetter letter, int size, LetterColors colors);

}  // namespace NextKey
