// VKey - Settings must not revert fields other windows edit
// SPDX-License-Identifier: GPL-3.0-only

#include <gtest/gtest.h>

#include "core/config/SettingsFieldOwnership.h"

namespace NextKey {
namespace {

TEST(SettingsFieldOwnership, KeepsOwnEditsAndTakesTheRestFromDisk) {
    TypingConfig settings;
    settings.inputMethod = InputMethod::VNI;
    settings.autoCaps = true;

    TypingConfig disk;
    disk.spellExclusions = {L"hđ"};
    disk.customKeyMap['s'] = TypingAction::ToneAcute;
    disk.macroTriggerEnter = false;
    disk.escRestoreRawEnabled = true;
    disk.learnRefusedWords = false;

    TakeFieldsEditedElsewhere(settings, disk);

    EXPECT_EQ(settings.inputMethod, InputMethod::VNI);
    EXPECT_TRUE(settings.autoCaps);
    EXPECT_EQ(settings.spellExclusions, disk.spellExclusions);
    EXPECT_EQ(settings.customKeyMap, disk.customKeyMap);
    EXPECT_FALSE(settings.macroTriggerEnter);
    EXPECT_TRUE(settings.escRestoreRawEnabled);
    EXPECT_FALSE(settings.learnRefusedWords);
}

}  // namespace
}  // namespace NextKey
