// VKey - Quick-convert shared logic tests
// SPDX-License-Identifier: GPL-3.0-only

#include <gtest/gtest.h>

#include "core/QuickConvertLogic.h"
#include "core/engine/CodeTableConverter.h"

namespace NextKey {
namespace {

TEST(QuickConvertBackendDecision, UsesHookUnlessTsfAppAndNativeReady) {
    EXPECT_EQ(DecideQuickConvertBackend(false, false), QuickConvertBackend::HookClipboard);
    EXPECT_EQ(DecideQuickConvertBackend(false, true), QuickConvertBackend::HookClipboard);
    EXPECT_EQ(DecideQuickConvertBackend(true, false), QuickConvertBackend::HookClipboard);
    EXPECT_EQ(DecideQuickConvertBackend(true, true), QuickConvertBackend::TsfNative);
}

TEST(QuickConvertLogic, AppliesConfiguredCaseWithoutDuplicatingBackendRules) {
    ConvertConfig config{};
    config.capsFirst = true;

    EXPECT_EQ(ApplyQuickConvertConfig(L"vkey.com. vKey API", config),
              L"Vkey.com. VKey API");
}

TEST(QuickConvertLogic, RemoveMarkRunsBeforeCaseConversion) {
    ConvertConfig config{};
    config.removeMark = true;
    config.allCaps = true;

    EXPECT_EQ(ApplyQuickConvertConfig(L"Việt Nam", config), L"VIET NAM");
}

// "ờ" is stored in TCVN3 with the code of "ê", so upper-casing the encoded text
// turned it into the code of "ấ".
TEST(QuickConvertLogic, OptionsApplyToLettersNotToLegacyCodes) {
    ConvertConfig config{};
    config.allCaps = true;
    config.destEncoding = static_cast<uint8_t>(CodeTable::TCVN3);
    EXPECT_EQ(ApplyQuickConvertConfig(L"đường", config), L"\x00A7\x00A6\x00EANG");

    config.allCaps = false;
    config.removeMark = true;
    config.destEncoding = static_cast<uint8_t>(CodeTable::VNIWindows);
    EXPECT_EQ(ApplyQuickConvertConfig(L"Việt Nam", config), L"Viet Nam");
}

// The cycle applies one option at a time to the original text, which can be in any table.
TEST(QuickConvertLogic, SingleOptionsKeepTheTableOfTheSource) {
    const std::wstring text = L"đường việt nam. ấm áp QUÝ GIÁ thổi";
    for (const CodeTable table : {CodeTable::Unicode, CodeTable::TCVN3, CodeTable::VNIWindows,
                                  CodeTable::UnicodeCompound, CodeTable::VietnameseLocale}) {
        ConvertConfig config{};
        config.sourceEncoding = static_cast<uint8_t>(table);
        const std::wstring input = CodeTableConverter::EncodeString(text, table);
        // TCVN3 has no capitals with a tone, so its letters can differ from `text`.
        const std::wstring letters = CodeTableConverter::DecodeString(input, table);
        for (const QuickConvertOption option : {
                 QuickConvertOption::Upper, QuickConvertOption::Lower, QuickConvertOption::SentenceCase,
                 QuickConvertOption::TitleCase, QuickConvertOption::RemoveDiacritics}) {
            const std::wstring expected = CodeTableConverter::EncodeString(
                ApplyQuickConvertOption(letters, option, ConvertConfig{}), table);
            EXPECT_EQ(ApplyQuickConvertOption(input, option, config), expected)
                << static_cast<int>(table) << " " << static_cast<int>(option);
        }
    }
}

// A user can leave an old table selected and only change the case of Unicode text.
TEST(QuickConvertLogic, UnicodeTextStaysUnicodeWithoutAConversion) {
    ConvertConfig config{};
    config.sourceEncoding = config.destEncoding = static_cast<uint8_t>(CodeTable::TCVN3);
    config.allCaps = true;
    EXPECT_EQ(ApplyQuickConvertConfig(L"đường", config), L"ĐƯỜNG");
}

TEST(QuickConvertLogic, EnabledOptionsFollowStableCycleOrder) {
    ConvertConfig config{};
    config.allLower = true;
    config.capsFirst = true;
    config.removeMark = true;

    const auto options = GetEnabledQuickConvertOptions(config);
    ASSERT_EQ(options.size(), 3u);
    EXPECT_EQ(options[0], QuickConvertOption::Lower);
    EXPECT_EQ(options[1], QuickConvertOption::SentenceCase);
    EXPECT_EQ(options[2], QuickConvertOption::RemoveDiacritics);
}

}  // namespace
}  // namespace NextKey
