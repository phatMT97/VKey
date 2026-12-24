// VKey - File bytes <-> text tests
// SPDX-License-Identifier: GPL-3.0-only

#include <gtest/gtest.h>

#include "core/TextFileCodec.h"
#include "core/engine/CodeTableConverter.h"

namespace NextKey {
namespace {

constexpr CodeTable kLegacyTables[] = {
    CodeTable::TCVN3, CodeTable::VNIWindows, CodeTable::VietnameseLocale};

const std::wstring kUpperLetters =
    L"ÀÁẢÃẠĂẰẮẲẴẶÂẦẤẨẪẬĐÈÉẺẼẸÊỀẾỂỄỆÌÍỈĨỊÒÓỎÕỌÔỒỐỔỖỘƠỜỚỞỠỢÙÚỦŨỤƯỪỨỬỮỰỲÝỶỸỴ";
const std::wstring kLowerLetters =
    L"àáảãạăằắẳẵặâầấẩẫậđèéẻẽẹêềếểễệìíỉĩịòóỏõọôồốổỗộơờớởỡợùúủũụưừứửữựỳýỷỹỵ";

// Word and browsers put these in ordinary text; no legacy table defines their bytes.
const std::wstring kPunctuation = L"“”‘’…–—•€™‚„†‡‰‹›ŠšŒœŽžŸƒˆ˜\u00A0°±";

std::wstring DecodeText(std::string_view bytes, CodeTable table) {
    return TextFileCodec::Decode(bytes, table).text;
}

/// What `text` becomes after being written and read back. TCVN3 stores a toned
/// capital with the byte of its small letter: its capitals live in a second font.
std::wstring ExpectedBack(const std::wstring& text, CodeTable table) {
    if (table != CodeTable::TCVN3) return text;
    const std::wstring kept = L"ĂÂĐÊÔƠƯ";
    std::wstring result;
    for (const wchar_t ch : text) {
        result += kept.find(ch) == std::wstring::npos && kUpperLetters.find(ch) != std::wstring::npos
            ? CodeTableConverter::ToLower(std::wstring(1, ch))
            : std::wstring(1, ch);
    }
    return result;
}

TEST(TextFileCodec, EveryLetterAndCommonPunctuationSurvivesEachLegacyTable) {
    ASSERT_EQ(kUpperLetters.size(), 67u);
    ASSERT_EQ(kLowerLetters.size(), 67u);
    std::wstring text = kPunctuation;
    for (const wchar_t letter : kUpperLetters + kLowerLetters) {
        text += letter;
        text += L"“a” – 1.000…\r\n";
    }
    for (const CodeTable table : kLegacyTables) {
        const auto encoded = TextFileCodec::Encode(text, table);
        EXPECT_EQ(encoded.lostCount, 0u) << static_cast<int>(table);
        EXPECT_EQ(DecodeText(encoded.bytes, table), ExpectedBack(text, table))
            << static_cast<int>(table);
    }
}

// A letter followed by another must not form the byte pair of a third one.
TEST(TextFileCodec, EveryPairOfLettersSurvivesEachLegacyTable) {
    const std::wstring letters = kUpperLetters + kLowerLetters + L"aeiouyAEIOUY";
    std::wstring text;
    for (const wchar_t first : letters) {
        for (const wchar_t second : letters) {
            text += first;
            text += second;
            text += L' ';
        }
    }
    for (const CodeTable table : kLegacyTables) {
        const auto encoded = TextFileCodec::Encode(text, table);
        EXPECT_EQ(encoded.lostCount, 0u) << static_cast<int>(table);
        EXPECT_TRUE(DecodeText(encoded.bytes, table) == ExpectedBack(text, table))
            << static_cast<int>(table);
    }
}

TEST(TextFileCodec, WritesPunctuationAsWindows1252) {
    for (const CodeTable table : kLegacyTables) {
        const auto encoded = TextFileCodec::Encode(L"“a”…€–—•™", table);
        EXPECT_EQ(encoded.bytes, "\x93" "a\x94\x85\x80\x96\x97\x95\x99") << static_cast<int>(table);
        EXPECT_EQ(encoded.lostCount, 0u) << static_cast<int>(table);
    }
}

TEST(TextFileCodec, WritesKnownBytesOfEachTable) {
    EXPECT_EQ(TextFileCodec::Encode(L"Tiếng Việt", CodeTable::TCVN3).bytes, "Ti\xD5ng Vi\xD6t");
    EXPECT_EQ(TextFileCodec::Encode(L"Tiếng Việt", CodeTable::VNIWindows).bytes,
              "Tie\xE1ng Vie\xE4t");
    EXPECT_EQ(TextFileCodec::Encode(L"Tiếng Việt", CodeTable::VietnameseLocale).bytes,
              "Ti\xEA\xECng Vi\xEA\xF2t");
}

struct Collision {
    CodeTable table;
    std::wstring text;
};

TEST(TextFileCodec, ReplacesCharactersWhoseByteMeansVietnamese) {
    const Collision collisions[] = {
        // ¨ © « ® ¬ µ · » § are ă â ô đ ơ à ã ằ Đ in TCVN3.
        {CodeTable::TCVN3, L"¨©«®¬µ·»§"},
        // Ä ä å ö ñ æ are the mark of Ậ, of ậ, of ẩ, then ư đ ỉ in VNI.
        {CodeTable::VNIWindows, L"ÄäåöñæÆ"},
        // Ð ð Þ are Đ đ and the tilde mark in CP1258.
        {CodeTable::VietnameseLocale, L"ÐðÞ"},
    };
    for (const auto& [table, text] : collisions) {
        const auto encoded = TextFileCodec::Encode(text, table);
        EXPECT_EQ(encoded.bytes, std::string(text.size(), '?')) << static_cast<int>(table);
        EXPECT_EQ(encoded.lostCount, text.size()) << static_cast<int>(table);
    }
    // The same characters are fine where their byte is free.
    EXPECT_EQ(TextFileCodec::Encode(L"«©»", CodeTable::VNIWindows).bytes, "\xAB\xA9\xBB");
    EXPECT_EQ(TextFileCodec::Encode(L"äå", CodeTable::VietnameseLocale).bytes, "\xE4\xE5");
}

TEST(TextFileCodec, CountsEachCharacterThatExistsInNoTableOnce) {
    // The emoji is a surrogate pair on Windows but still one character.
    const std::wstring text = L"a→b 😀 Ж á";
    for (const CodeTable table : kLegacyTables) {
        const auto encoded = TextFileCodec::Encode(text, table);
        EXPECT_EQ(encoded.lostCount, 3u) << static_cast<int>(table);
        EXPECT_EQ(DecodeText(encoded.bytes, table), L"a?b ? ? á") << static_cast<int>(table);
    }
}

TEST(TextFileCodec, UnassignedWindows1252BytesPassThrough) {
    const std::string bytes = "\x81\x8D\x8F\x90\x9D";
    for (const CodeTable table : kLegacyTables) {
        const auto encoded = TextFileCodec::Encode(DecodeText(bytes, table), table);
        EXPECT_EQ(encoded.bytes, bytes) << static_cast<int>(table);
        EXPECT_EQ(encoded.lostCount, 0u) << static_cast<int>(table);
    }
}

TEST(TextFileCodec, BomDecidesTheEncodingWhateverTheTable) {
    const std::string utf8 = "\xEF\xBB\xBF" "\xE1\xBB\x9B";               // ớ
    const std::string utf16le("\xFF\xFE\xDB\x1E\x3D\xD8\x00\xDE", 8);     // ớ😀
    const std::string utf16be("\xFE\xFF\x1E\xDB\xD8\x3D\xDE\x00", 8);     // ớ😀
    for (const CodeTable table : {CodeTable::Unicode, CodeTable::TCVN3, CodeTable::VNIWindows,
                                  CodeTable::UnicodeCompound, CodeTable::VietnameseLocale}) {
        EXPECT_EQ(DecodeText(utf8, table), L"ớ") << static_cast<int>(table);
        EXPECT_EQ(DecodeText(utf16le, table), L"ớ😀") << static_cast<int>(table);
        EXPECT_EQ(DecodeText(utf16be, table), L"ớ😀") << static_cast<int>(table);
    }
}

// Text typed with a TCVN3 font and saved by Notepad as "Unicode": the letters are
// Latin-1 characters in a UTF-16 file and still have to go through the table.
TEST(TextFileCodec, LegacyTextInsideAUnicodeFileGoesThroughTheTable) {
    const std::string bytes("\xFF\xFE" "V\0i\0\xD6\0t\0", 10);
    EXPECT_EQ(DecodeText(bytes, CodeTable::TCVN3), L"Việt");
}

TEST(TextFileCodec, OddLengthUtf16ShowsTheCutCharacter) {
    EXPECT_EQ(DecodeText(std::string("\xFF\xFE" "a\0b", 5), CodeTable::Unicode), L"a\xFFFD");
    EXPECT_EQ(DecodeText(std::string("\xFF\xFE" "a", 3), CodeTable::Unicode), L"\xFFFD");
    // Half a surrogate pair is cut text too.
    EXPECT_EQ(DecodeText(std::string("\xFF\xFE" "a\0\x3D\xD8", 6), CodeTable::Unicode), L"a\xFFFD");
}

TEST(TextFileCodec, EmptyFiles) {
    for (const std::string_view bytes : {"", "\xEF\xBB\xBF", "\xFF\xFE", "\xFE\xFF"}) {
        EXPECT_EQ(DecodeText(bytes, CodeTable::Unicode), L"");
        EXPECT_EQ(DecodeText(bytes, CodeTable::TCVN3), L"");
        EXPECT_EQ(TextFileCodec::ToUtf8(bytes), "");
    }
    for (const CodeTable table : {CodeTable::Unicode, CodeTable::TCVN3}) {
        const auto encoded = TextFileCodec::Encode(L"", table);
        EXPECT_EQ(encoded.bytes, "");
        EXPECT_EQ(encoded.lostCount, 0u);
    }
}

TEST(TextFileCodec, InvalidUtf8BecomesReplacementCharacters) {
    EXPECT_EQ(DecodeText("a\xFF" "b", CodeTable::Unicode), L"a\xFFFD" L"b");
    EXPECT_EQ(DecodeText("\xC0\xAF", CodeTable::Unicode), L"\xFFFD\xFFFD");          // overlong /
    EXPECT_EQ(DecodeText("\xE1\xBB", CodeTable::Unicode), L"\xFFFD");                // cut-off ớ
    EXPECT_EQ(TextFileCodec::Encode(L"\xFFFD", CodeTable::TCVN3).lostCount, 1u);
}

TEST(TextFileCodec, UnicodeTablesAreWrittenAsUtf8) {
    const auto encoded = TextFileCodec::Encode(L"Việt “ớ” 😀", CodeTable::Unicode);
    EXPECT_EQ(encoded.bytes, "Vi\xE1\xBB\x87t \xE2\x80\x9C\xE1\xBB\x9B\xE2\x80\x9D \xF0\x9F\x98\x80");
    EXPECT_EQ(encoded.lostCount, 0u);
    EXPECT_EQ(TextFileCodec::Encode(L"á", CodeTable::UnicodeCompound).bytes, "a\xCC\x81");
    EXPECT_EQ(DecodeText("a\xCC\x81", CodeTable::UnicodeCompound), L"á");
}

TEST(TextFileCodec, Utf8BomIsKeptOnlyForUnicodeFiles) {
    const auto decoded = TextFileCodec::Decode("\xEF\xBB\xBF" "a", CodeTable::Unicode);
    EXPECT_TRUE(decoded.utf8Bom);
    EXPECT_EQ(decoded.text, L"a");
    EXPECT_EQ(TextFileCodec::Encode(L"a", CodeTable::Unicode, true).bytes, "\xEF\xBB\xBF" "a");
    EXPECT_EQ(TextFileCodec::Encode(L"a", CodeTable::TCVN3, true).bytes, "a");
}

TEST(TextFileCodec, ToUtf8OnlyConvertsFilesWithABom) {
    EXPECT_EQ(TextFileCodec::ToUtf8("vn:Vi\xE1\xBB\x87t"), "vn:Vi\xE1\xBB\x87t");
    EXPECT_EQ(TextFileCodec::ToUtf8("\xEF\xBB\xBF" "vn"), "vn");
    EXPECT_EQ(TextFileCodec::ToUtf8(std::string("\xFF\xFE" "v\0\xC7\x1E", 6)), "v\xE1\xBB\x87");
    EXPECT_EQ(TextFileCodec::ToUtf8(std::string("\xFE\xFF" "\0v\x1E\xC7", 6)), "v\xE1\xBB\x87");
}

TEST(TextFileCodec, TellsTextFromBinaryFiles) {
    using namespace std::string_view_literals;
    EXPECT_TRUE(TextFileCodec::IsPlainText("Vi\xD6t Nam"sv));
    EXPECT_TRUE(TextFileCodec::IsPlainText("\xFF\xFEV\0i\0"sv));
    EXPECT_TRUE(TextFileCodec::IsPlainText(""sv));
    EXPECT_FALSE(TextFileCodec::IsPlainText("PK\x03\x04\x14\0\x06\0"sv));              // .docx
    EXPECT_FALSE(TextFileCodec::IsPlainText("\xD0\xCF\x11\xE0\xA1\xB1\x1A\xE1\0\0"sv));  // .doc
}

}  // namespace
}  // namespace NextKey
