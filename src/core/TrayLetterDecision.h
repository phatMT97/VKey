// VKey - Which letter the tray icon shows, and in which colors
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "LetterShapes.h"
#include "SystemConfig.h"

namespace NextKey {

/// The colors of the logo: white or black, and coral. COLORREF order.
[[nodiscard]] constexpr LetterColors LogoLetterColors(bool darkGround) noexcept {
    return darkGround ? LetterColors{0x00FFFFFF, 0x00637AFF}   // #FFFFFF, #FF7A63
                      : LetterColors{0x001B1614, 0x002A41E8};  // #14161B, #E8412A
}

struct TrayLetterInputs {
    IconStyle style = IconStyle::Color;
    bool vietnamese = true;
    bool showsTsf = false;  // the focused app uses TSF, and the user wants to see that
    bool darkTaskbar = false;
    uint32_t colorV = 0;  // for IconStyle::Custom, 0 = DEFAULT_ICON_COLOR_V
    uint32_t colorE = 0;  // for IconStyle::Custom, 0 = DEFAULT_ICON_COLOR_E
};

struct TrayLetter {
    IconLetter letter = IconLetter::V;
    LetterColors colors;

    bool operator==(const TrayLetter&) const = default;
};

[[nodiscard]] constexpr TrayLetter DecideTrayLetter(const TrayLetterInputs& in) noexcept {
    const IconLetter letter = in.showsTsf   ? IconLetter::T
                            : in.vietnamese ? IconLetter::V
                                            : IconLetter::E;
    if (in.style == IconStyle::Custom) {
        const uint32_t chosen = in.vietnamese ? in.colorV : in.colorE;
        const uint32_t usual = in.vietnamese ? DEFAULT_ICON_COLOR_V : DEFAULT_ICON_COLOR_E;
        const uint32_t color = chosen != 0 ? chosen : usual;
        return {letter, {color, color}};
    }

    LetterColors colors = LogoLetterColors(in.darkTaskbar);
    if (in.showsTsf) {
        // One letter for both modes, so its accent has to tell them apart.
        if (!in.vietnamese) colors.accent = DEFAULT_ICON_COLOR_E;
        return {letter, colors};
    }
    switch (in.style) {
        case IconStyle::Dark:
            return {letter, {0x00FFFFFF, 0x00FFFFFF}};
        case IconStyle::Light:
            return {letter, {0x00000000, 0x00000000}};
        case IconStyle::Auto:
            return {letter, {colors.body, colors.body}};
        default:
            return {letter, colors};
    }
}

}  // namespace NextKey
