// Tests for DecidePerAppMode — pure per-app mode-lock resolution — and for
// RememberAppMode, the Smart Switch list. HookEngine/FocusOwner are
// Windows-only; both are extracted so they are verified in isolation on Linux.
// SPDX-License-Identifier: GPL-3.0-only

#include <gtest/gtest.h>

#include "core/PerAppModeDecision.h"

using NextKey::DecidePerAppMode;
using NextKey::PerAppMode;
using NextKey::RememberAppMode;

TEST(PerAppModeDecision, NeitherSet_None) {
    EXPECT_EQ(DecidePerAppMode(/*excluded*/ false, /*forcedVn*/ false),
              PerAppMode::None);
}

TEST(PerAppModeDecision, ExcludedOnly_ForceEnglish) {
    EXPECT_EQ(DecidePerAppMode(/*excluded*/ true, /*forcedVn*/ false),
              PerAppMode::ForceEnglish);
}

TEST(PerAppModeDecision, ForcedVnOnly_ForceVietnamese) {
    EXPECT_EQ(DecidePerAppMode(/*excluded*/ false, /*forcedVn*/ true),
              PerAppMode::ForceVietnamese);
}

TEST(PerAppModeDecision, BothSet_ExcludedWins) {
    // Corrupted / hand-edited config: an exe listed in BOTH sets. Excluded
    // (transparent) must win — never lock the user out of English by forcing V.
    EXPECT_EQ(DecidePerAppMode(/*excluded*/ true, /*forcedVn*/ true),
              PerAppMode::ForceEnglish);
}

using AppModes = std::unordered_map<std::wstring, bool>;

TEST(RememberAppMode, KnownAppWithSameModeIsNoChange) {
    AppModes modes{{L"word.exe", true}, {L"code.exe", false}};
    const AppModes before = modes;
    EXPECT_FALSE(RememberAppMode(modes, L"word.exe", true, 10));
    EXPECT_FALSE(RememberAppMode(modes, L"code.exe", false, 10));
    EXPECT_EQ(modes, before);
}

TEST(RememberAppMode, KnownAppWithOtherModeIsUpdated) {
    AppModes modes{{L"word.exe", true}, {L"code.exe", false}};
    EXPECT_TRUE(RememberAppMode(modes, L"word.exe", false, 10));
    EXPECT_EQ(modes, (AppModes{{L"word.exe", false}, {L"code.exe", false}}));
}

TEST(RememberAppMode, NewAppIsAdded) {
    AppModes modes{{L"word.exe", true}};
    EXPECT_TRUE(RememberAppMode(modes, L"code.exe", false, 10));
    EXPECT_EQ(modes, (AppModes{{L"word.exe", true}, {L"code.exe", false}}));
}

// The limit used to be checked before the lookup, so leaving an app that was
// already in a full list forgot every other app.
TEST(RememberAppMode, FullListIsClearedOnlyForANewApp) {
    AppModes modes{{L"word.exe", true}, {L"code.exe", false}};
    EXPECT_FALSE(RememberAppMode(modes, L"word.exe", true, 2));
    EXPECT_TRUE(RememberAppMode(modes, L"word.exe", false, 2));
    EXPECT_EQ(modes, (AppModes{{L"word.exe", false}, {L"code.exe", false}}));
    EXPECT_TRUE(RememberAppMode(modes, L"new.exe", true, 2));
    EXPECT_EQ(modes, (AppModes{{L"new.exe", true}}));
}
