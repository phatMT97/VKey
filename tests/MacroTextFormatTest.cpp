// VKey - Macro import/export text format tests
// SPDX-License-Identifier: GPL-3.0-only

#include <gtest/gtest.h>

#include <map>
#include <sstream>
#include <string>

#include "app/helpers/MacroTextFormat.h"

namespace NextKey {
namespace {

using Macros = std::map<std::string, std::string>;

Macros Parse(const std::string& text) {
    std::istringstream input(text);
    Macros macros;
    ParseMacroText(input, [&](std::string key, std::string value) {
        macros[std::move(key)] = std::move(value);
    });
    return macros;
}

TEST(MacroTextFormat, KeysWithSeparatorOrCommentCharactersSurvive) {
    const Macros macros{{":)", "mặt cười"}, {";a", "x"}, {"#1", "số một"},
                        {"a:b", "c:d"}, {"c\\", "\\n"}, {"vn", "Việt Nam: ok"}};
    EXPECT_EQ(Parse(FormatMacroText(macros)), macros);
}

TEST(MacroTextFormat, OrdinaryKeysKeepTheOpenKeyFormat) {
    EXPECT_EQ(FormatMacroText(Macros{{"vn", "Việt Nam"}}),
              std::string(kMacroFileHeader) + "vn:Việt Nam\n");
}

TEST(MacroTextFormat, UnmarkedFilesTreatBackslashLiterally) {
    EXPECT_EQ(Parse("\xEF\xBB\xBF;OpenKey\r\nc\\:x\r\n\\\\:y\r\n"),
              (Macros{{"c\\", "x"}, {"\\\\", "y"}}));
}

TEST(MacroTextFormat, SkipsMalformedEntries) {
    EXPECT_TRUE(Parse(":x\nkey\nkey:\n").empty());
}

TEST(MacroTextFormat, TabSeparatedLineIsNotAnEntry) {
    EXPECT_EQ(Parse("kg\tKính gửi:\nweb\thttps://a.vn\nok:one\ttwo\n"),
              (Macros{{"ok", "one\ttwo"}}));
}

TEST(MacroTextFormat, LimitCountsCharactersNotBytes) {
    const std::wstring key(32, L'ế');
    EXPECT_TRUE(ConfigManager::IsMacroWithinLimits(key, std::wstring(20480, L'ệ')));
    EXPECT_FALSE(ConfigManager::IsMacroWithinLimits(key + L'a', L"x"));
    EXPECT_FALSE(ConfigManager::IsMacroWithinLimits(L"a", std::wstring(20481, L'x')));
}

}  // namespace
}  // namespace NextKey
