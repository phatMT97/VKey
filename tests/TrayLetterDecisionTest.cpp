// VKey - Tests for the letter in the tray and its colors
// SPDX-License-Identifier: GPL-3.0-only

#include "core/TrayLetterDecision.h"

#include <gtest/gtest.h>

namespace NextKey {
namespace {

constexpr uint32_t WHITE = 0x00FFFFFF;
constexpr uint32_t BLACK = 0x00000000;

TEST(TrayLetterDecisionTest, UsualIconIsTheLogoOnThisTaskbar) {
    const TrayLetter dark = DecideTrayLetter({.vietnamese = true, .darkTaskbar = true});
    EXPECT_EQ(dark, (TrayLetter{IconLetter::V, LogoLetterColors(true)}));
    EXPECT_EQ(dark.colors.body, WHITE);

    const TrayLetter light = DecideTrayLetter({.vietnamese = false, .darkTaskbar = false});
    EXPECT_EQ(light, (TrayLetter{IconLetter::E, LogoLetterColors(false)}));
    EXPECT_NE(light.colors.accent, light.colors.body);
}

TEST(TrayLetterDecisionTest, WhiteAndBlackIgnoreTheTaskbar) {
    for (const bool darkTaskbar : {true, false}) {
        EXPECT_EQ(DecideTrayLetter({.style = IconStyle::Dark, .darkTaskbar = darkTaskbar}).colors,
                  (LetterColors{WHITE, WHITE}));
        EXPECT_EQ(DecideTrayLetter({.style = IconStyle::Light, .darkTaskbar = darkTaskbar}).colors,
                  (LetterColors{BLACK, BLACK}));
    }
}

TEST(TrayLetterDecisionTest, AutoIsOneColorThatFollowsTheTaskbar) {
    const LetterColors dark = DecideTrayLetter({.style = IconStyle::Auto, .darkTaskbar = true}).colors;
    const LetterColors light = DecideTrayLetter({.style = IconStyle::Auto, .darkTaskbar = false}).colors;
    EXPECT_EQ(dark, (LetterColors{WHITE, WHITE}));
    EXPECT_EQ(light.body, light.accent);
    EXPECT_NE(light, dark);
}

TEST(TrayLetterDecisionTest, CustomStartsWithRedAndBlue) {
    const auto colorsOf = [](bool vietnamese, uint32_t colorV, uint32_t colorE) {
        return DecideTrayLetter({.style = IconStyle::Custom, .vietnamese = vietnamese,
                                 .colorV = colorV, .colorE = colorE}).colors;
    };
    EXPECT_EQ(colorsOf(true, 0, 0), (LetterColors{DEFAULT_ICON_COLOR_V, DEFAULT_ICON_COLOR_V}));
    EXPECT_EQ(colorsOf(false, 0, 0), (LetterColors{DEFAULT_ICON_COLOR_E, DEFAULT_ICON_COLOR_E}));
    EXPECT_EQ(colorsOf(true, 0x123456, 0x654321), (LetterColors{0x123456, 0x123456}));
    EXPECT_EQ(colorsOf(false, 0x123456, 0x654321), (LetterColors{0x654321, 0x654321}));
}

TEST(TrayLetterDecisionTest, TsfLetterTellsTheModesApartInEveryStyle) {
    for (const IconStyle style : {IconStyle::Color, IconStyle::Dark, IconStyle::Light,
                                  IconStyle::Custom, IconStyle::Auto}) {
        for (const bool darkTaskbar : {true, false}) {
            TrayLetterInputs in{.style = style, .showsTsf = true, .darkTaskbar = darkTaskbar};
            const TrayLetter vietnamese = DecideTrayLetter(in);
            in.vietnamese = false;
            const TrayLetter english = DecideTrayLetter(in);
            EXPECT_EQ(vietnamese.letter, IconLetter::T);
            EXPECT_EQ(english.letter, IconLetter::T);
            EXPECT_NE(vietnamese.colors.accent, english.colors.accent);
        }
    }
}

}  // namespace
}  // namespace NextKey
