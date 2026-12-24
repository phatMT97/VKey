// VKey - ListImport tests
// SPDX-License-Identifier: GPL-3.0-only
//
// "Replace" used to clear the list before reading the file, so a file that VKey
// could not read left the user with an empty list.

#include <gtest/gtest.h>

#include <cstddef>
#include <istream>
#include <map>
#include <string>
#include <utility>
#include <vector>

#ifdef _WIN32
#include "app/helpers/ExcludedAppsStore.h"
#endif
#include "app/helpers/ListImport.h"
#include "app/helpers/MacroTextFormat.h"

namespace NextKey {
namespace {

using Macros = std::map<std::string, std::string>;

size_t ParseMacros(std::istream& input, Macros& macros) {
    size_t count = 0;
    ParseMacroText(input, [&](std::string key, std::string value) {
        macros[std::move(key)] = std::move(value);
        ++count;
    });
    return count;
}

std::string Utf16(const std::u16string& text, bool bigEndian, bool bom) {
    std::string bytes;
    const auto append = [&](char16_t unit) {
        const char low = static_cast<char>(unit & 0xFF);
        const char high = static_cast<char>(unit >> 8);
        bytes += bigEndian ? high : low;
        bytes += bigEndian ? low : high;
    };
    if (bom) append(0xFEFF);
    for (const char16_t unit : text) append(unit);
    return bytes;
}

const Macros kCurrent{{"btv", "Ban Thường vụ"}, {"vn", "Việt Nam"}};

TEST(ListImport, ReplaceKeepsTheListWhenNothingWasRead) {
    const std::string unreadable[] = {
        "",
        "\xEF\xBB\xBF",
        ";only a comment\r\n\r\n",
        "btv\tBan Thường vụ\r\nvn\tViệt Nam\r\n",
        "kg\tKính gửi:\r\nweb\thttps://example.com\r\n",
        "just some prose\n",
        Utf16(u"hn:Hà Nội\r\nvn:Việt Nam\r\n", false, false),
        std::string("\x89PNG\r\n\x1A\n\0\0\0\rIHDR\0:\0\0", 20),
    };
    for (const std::string& bytes : unreadable) {
        for (const bool replace : {true, false}) {
            Macros macros = kCurrent;
            EXPECT_FALSE(ApplyListImport(bytes, replace, macros, ParseMacros)) << bytes;
            EXPECT_EQ(macros, kCurrent) << bytes;
        }
    }
}

TEST(ListImport, ReplaceAndAppend) {
    const std::string file = ";VKey\nhn:Hà Nội\nvn:Việt Nam Cộng\n";

    Macros replaced = kCurrent;
    EXPECT_TRUE(ApplyListImport(file, true, replaced, ParseMacros));
    EXPECT_EQ(replaced, (Macros{{"hn", "Hà Nội"}, {"vn", "Việt Nam Cộng"}}));

    Macros appended = kCurrent;
    EXPECT_TRUE(ApplyListImport(file, false, appended, ParseMacros));
    EXPECT_EQ(appended,
              (Macros{{"btv", "Ban Thường vụ"}, {"hn", "Hà Nội"}, {"vn", "Việt Nam Cộng"}}));
}

TEST(ListImport, ReadsEveryBom) {
    const std::u16string text = u"hn:Hà Nội\r\nvui:😀\r\n";
    const Macros expected{{"hn", "Hà Nội"}, {"vui", "😀"}};
    for (const std::string& bytes : {Utf16(text, false, true), Utf16(text, true, true),
                                     std::string("\xEF\xBB\xBFhn:Hà Nội\r\nvui:😀\r\n")}) {
        Macros macros = kCurrent;
        EXPECT_TRUE(ApplyListImport(bytes, true, macros, ParseMacros));
        EXPECT_EQ(macros, expected);
    }
}

#ifdef _WIN32
TEST(ListImport, AppListsRefuseOtherTextFiles) {
    const TaggedAppList current{{L"excel.exe", kTaggedModeV}, {L"notepad.exe", kTaggedModeE}};
    for (const char* bytes : {"ubnd\nh\xC4\x91\n", "[features]\nspell_check = true\n",
                              "# Notes\nInstall vkey.exe\nSee docs/GUIDE.md first\nThen sign in again.\n"}) {
        TaggedAppList list = current;
        EXPECT_FALSE(ApplyListImport(bytes, true, list, ImportTaggedApps)) << bytes;
        EXPECT_EQ(list, current) << bytes;
        std::vector<std::wstring> names{L"excel.exe"};
        EXPECT_FALSE(ApplyListImport(bytes, true, names, ImportAppNames)) << bytes;
        EXPECT_EQ(names.size(), 1u) << bytes;
    }
}

TEST(ListImport, AppListsTakeNamesAndPaths) {
    TaggedAppList list{{L"notepad.exe", kTaggedModeE}};
    EXPECT_TRUE(ApplyListImport(";VKey\r\nC:\\Tools\\Foo.exe --flag\r\nZalo Web.exe|V\r\nsoffice.bin\r\nnot an app\r\n",
                                true, list, ImportTaggedApps));
    EXPECT_EQ(list, (TaggedAppList{{L"foo.exe", kTaggedModeE}, {L"zalo web.exe", kTaggedModeV},
                                   {L"soffice.bin", kTaggedModeE}}));
}
#endif

}  // namespace
}  // namespace NextKey
