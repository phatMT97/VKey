// VKey - Code table conversion inside RTF documents, tests
// SPDX-License-Identifier: GPL-3.0-only

#include <gtest/gtest.h>

#include "core/RtfConverter.h"
#include "core/engine/CodeTableConverter.h"

#include <string>
#include <string_view>

namespace NextKey {
namespace {

ConvertConfig Tables(CodeTable from, CodeTable to) {
    ConvertConfig config;
    config.sourceEncoding = static_cast<uint8_t>(from);
    config.destEncoding = static_cast<uint8_t>(to);
    return config;
}

ConvertConfig Unchanged() { return Tables(CodeTable::Unicode, CodeTable::Unicode); }

const std::string kFonts =
    R"({\fonttbl{\f0\froman\fcharset0 Times New Roman;}{\f1\fnil\fcharset163{\*\panose 02020603}Arial;})"
    R"({\f2\froman\fcharset0 VNI-Times;}{\f3\froman\fcharset2 Symbol;}{\f4\froman\fcharset0 .VnTime;})"
    R"({\f5\froman\fcharset0{\*\falt Times New Roman}.VnTimeH;}{\f6\fmodern\fcharset128 MS Mincho;}})";

std::string Document(std::string_view body) {
    return R"({\rtf1\ansi\ansicpg1252\uc1\deff0)" + kFonts + std::string(body) + "}";
}

/// The body after conversion. Everything around it has to come back unchanged.
std::string ConvertBody(std::string_view body, const ConvertConfig& config, size_t* lostCount = nullptr) {
    const auto result = RtfConverter::Convert(Document(body), config);
    if (!result) return "<no text>";
    if (lostCount) *lostCount = result->lostCount;
    const std::string head = Document("");
    const std::string_view bytes = result->bytes;
    if (!bytes.starts_with(std::string_view(head).substr(0, head.size() - 1)) || !bytes.ends_with('}')) {
        return "<markup changed> " + result->bytes;
    }
    return std::string(bytes.substr(head.size() - 1, bytes.size() - head.size()));
}

TEST(RtfConverter, RecognisesDocumentsByContent) {
    EXPECT_TRUE(RtfConverter::IsRtf(R"({\rtf1\ansi text})"));
    EXPECT_FALSE(RtfConverter::IsRtf("plain text {\\rtf1"));
    EXPECT_FALSE(RtfConverter::IsRtf(""));
}

// Word marks which font each byte uses, so a VNI letter can have markup inside.
TEST(RtfConverter, ReadsVniLettersAcrossMarkup) {
    const auto config = Tables(CodeTable::VNIWindows, CodeTable::Unicode);
    EXPECT_EQ(ConvertBody(R"(\f2 Vie\'e4t Nam)", config), R"(\f2 Vi\u7879?t Nam)");
    EXPECT_EQ(ConvertBody(R"({\loch\f2 Vie\hich\f2 \'e4\loch\f2 t})", config),
              R"({\loch\f2 Vi\u7879?\hich\f2 \loch\f2 t})");
    EXPECT_EQ(ConvertBody("\\f2 Vie\r\n\\'e4t", config), "\\f2 Vi\\u7879?\r\nt");
    EXPECT_EQ(ConvertBody(R"(\f2 ba\u249 ?ng)", config), R"(\f2 b\u225?ng)");
    // A dropped byte leaves its control word closed: "\hich" + "bc" is not "\hichbc".
    EXPECT_EQ(ConvertBody(R"(\f2 a\hich\'f9bc)", config), R"(\f2 \u225?\hich bc)");
    // The end of a paragraph keeps the letters on both sides apart.
    EXPECT_EQ(ConvertBody(R"(\f2 a\par \'f9)", config), R"(\f2 a\par \'f9)");
}

// WordPad writes Unicode text as code page 1258: letters and combining marks.
TEST(RtfConverter, ReadsVietnameseFontsAsCodePage1258) {
    const std::string body = R"(\f1 Vi\'ea\'f2t \'f0\'fd\'f5\'cc\'eang)";
    EXPECT_EQ(ConvertBody(body, Tables(CodeTable::Unicode, CodeTable::VNIWindows)),
              R"(\f1 Vie\u228?t \u241?\u246?\u244?\u248?e\u226?ng)");
    for (const CodeTable from : {CodeTable::Unicode, CodeTable::UnicodeCompound, CodeTable::VietnameseLocale}) {
        EXPECT_EQ(ConvertBody(R"(\f1 Vi\'ea\'f2t)", Tables(from, CodeTable::TCVN3)), R"(\f1 Vi\u214?t)");
    }
    EXPECT_EQ(ConvertBody(R"(\f1 vi\u7879?t)", Tables(CodeTable::Unicode, CodeTable::VietnameseLocale)),
              R"(\f1 vi\u234?\u803?t)");
}

// What WordPad on Windows 11 writes: every letter in the first code page that has it,
// and U+00AD, the TCVN3 code of "ư", as an optional hyphen.
TEST(RtfConverter, ReadsWordPadDocuments) {
    const std::string fonts = R"({\rtf1{\fonttbl{\f0\fnil\fcharset238 Calibri;}{\f1\fnil\fcharset163 Calibri;}{\f2\fnil\fcharset0 Calibri;}})";
    const auto toVni = RtfConverter::Convert(
        fonts + R"(\f0\'d0\u432?\f1\lang1066\u7901?ng \f0\'e3n \f2\'e0})", Tables(CodeTable::Unicode, CodeTable::VNIWindows));
    ASSERT_TRUE(toVni.has_value());
    EXPECT_EQ(toVni->bytes, fonts + R"(\f0\u209?\u246?\f1\lang1066\u244?\u248?ng \f0 a\u234?n \f2 a\u248?})");

    const auto fromTcvn3 = Tables(CodeTable::TCVN3, CodeTable::Unicode);
    EXPECT_EQ(ConvertBody(R"(\f4\'a7\-\'eang)", fromTcvn3), R"(\f4\u272?\u432?\u7901?ng)");
    // "₫" in a Vietnamese font has the byte of the TCVN3 letter "ỵ".
    EXPECT_EQ(ConvertBody(R"(\f4 \'fe\f1 5\'fe)", fromTcvn3), R"(\f4 \u7925?\f1 5\'fe)");

    ConvertConfig upper = Unchanged();
    upper.allCaps = true;
    EXPECT_EQ(ConvertBody(R"(a\-b)", upper), R"(A\-B)");
}

// ABC capital fonts draw small letters as capitals; the text has to become capitals
// or a heading turns small once its font is switched.
TEST(RtfConverter, TextInTcvn3CapitalFontsBecomesCapitals) {
    const auto config = Tables(CodeTable::TCVN3, CodeTable::Unicode);
    EXPECT_EQ(ConvertBody(R"({\f4 C\'e9ng ho\'b5}{\f5 c\'e9ng ho\'b5})", config),
              R"({\f4 C\u7897?ng ho\u224?}{\f5 C\u7896?NG HO\u192?})");
}

TEST(RtfConverter, UnicodeLettersInAnOldDocumentStayUnicodeWithoutAConversion) {
    ConvertConfig config = Tables(CodeTable::VNIWindows, CodeTable::VNIWindows);
    config.allCaps = true;
    EXPECT_EQ(ConvertBody(R"(\f2 Vie\'e4t \f0 Vi\u7879?t)", config), R"(\f2 VIE\u196?T \f0 VI\u7878?T)");
}

// Old documents often hold a line of Unicode text, and Unicode ones a paragraph in ".VnTime".
TEST(RtfConverter, OnlyTextInFontsOfTheSourceTableIsConverted) {
    const auto fromTcvn3 = Tables(CodeTable::TCVN3, CodeTable::Unicode);
    EXPECT_EQ(ConvertBody(R"(\f0 l\'e0 c\'e1 2 \'d7 3 \'a9\- \f2 Vie\'e4t \f4 Vi\'d6t)", fromTcvn3),
              R"(\f0 l\'e0 c\'e1 2 \'d7 3 \'a9\- \f2 Vie\'e4t \f4 Vi\u7879?t)");
    EXPECT_EQ(ConvertBody(R"(\f0 c\'f3 h\'f4m \f2 Vie\'e4t)", Tables(CodeTable::VNIWindows, CodeTable::Unicode)),
              R"(\f0 c\'f3 h\'f4m \f2 Vi\u7879?t)");

    size_t lostCount = 0;
    EXPECT_EQ(ConvertBody(R"(\f0 l\'e0 \f4 Vi\'d6t\-)", Tables(CodeTable::Unicode, CodeTable::TCVN3), &lostCount),
              R"(\f0 l\u181? \f4 Vi\'d6t\-)");
    EXPECT_EQ(lostCount, 0u);

    // Fonts that were switched already leave nothing to go by.
    EXPECT_EQ(ConvertBody(R"(\f0 Vi\'d6t \f4 Nam)", fromTcvn3), R"(\f0 Vi\u7879?t \f4 Nam)");
    // Unicode letters in an old font: an earlier conversion, before its fonts were switched.
    EXPECT_EQ(ConvertBody(R"(\f2 Vi\u7879?t l\'e0)", Tables(CodeTable::Unicode, CodeTable::TCVN3)),
              R"(\f2 Vi\u214?t l\u181?)");
    // Word can give plain letters another font than the marks.
    EXPECT_EQ(ConvertBody(R"({\loch\f0 Vie\hich\f2 \'e4\loch\f0 t})", Tables(CodeTable::VNIWindows, CodeTable::Unicode)),
              R"({\loch\f0 Vi\u7879?\hich\f2 \loch\f0 t})");
}

TEST(RtfConverter, TextOptionsReachEveryTable) {
    ConvertConfig config = Tables(CodeTable::TCVN3, CodeTable::Unicode);
    config.allCaps = true;
    EXPECT_EQ(ConvertBody(R"(\f0 l\'e0 \f1 l\'ea\'f2 \f2 la\'f8 \f4 l\'b5)", config),
              R"(\f0 L\u192? \f1 L\u7878? \f2 LA\u216? \f4 L\u192?)");
    config = Unchanged();
    config.removeMark = true;
    EXPECT_EQ(ConvertBody(R"(\f0 l\'e0 \f2 la\'f8 \f4 l\'b5\-)", config), R"(\f0 la \f2 la \f4 lau)");
}

TEST(RtfConverter, TellsWhenNoTextIsInTheSourceTable) {
    const auto wrongSource = [](std::string_view body, CodeTable from, CodeTable to) {
        const auto result = RtfConverter::Convert(Document(body), Tables(from, to));
        return result.has_value() && result->wrongSource;
    };
    const char* const tcvn3 = R"(\f0 Nam \f4 Vi\'d6t)";
    EXPECT_TRUE(wrongSource(tcvn3, CodeTable::Unicode, CodeTable::VNIWindows));
    EXPECT_TRUE(wrongSource(tcvn3, CodeTable::VNIWindows, CodeTable::Unicode));
    EXPECT_FALSE(wrongSource(tcvn3, CodeTable::TCVN3, CodeTable::Unicode));
    EXPECT_FALSE(wrongSource(tcvn3, CodeTable::Unicode, CodeTable::Unicode));
    EXPECT_FALSE(wrongSource(R"(\f0 l\'e0 \f4 Vi\'d6t)", CodeTable::Unicode, CodeTable::VNIWindows));
    EXPECT_FALSE(wrongSource(R"(\f4 plain \'93text\'94)", CodeTable::Unicode, CodeTable::VNIWindows));

    // A Vietnamese letter beyond a byte shows Unicode text, also in the old font of a file
    // that was converted before.
    for (const CodeTable from : {CodeTable::TCVN3, CodeTable::VNIWindows}) {
        for (const char* const font : {R"(\f0 )", R"(\f1 )", R"(\f2 )", R"(\f4 )"}) {
            const std::string words = std::string(font) + R"(ho\'e0 b\'ecnh)";
            EXPECT_TRUE(wrongSource(words + R"( \u272?\'e2y)", from, CodeTable::Unicode)) << words;
            EXPECT_TRUE(wrongSource(words + R"( Vie\u803?t)", from, CodeTable::Unicode)) << words;
        }
        EXPECT_TRUE(wrongSource(R"(\f0 \'a9 2024 \f4 T\u7921? do)", from, CodeTable::Unicode));
    }
    // Which of the letters are Unicode cannot be told, so neither can what to convert.
    EXPECT_TRUE(wrongSource(R"(\f0 Vi\'d6t \u272?\'e2y)", CodeTable::TCVN3, CodeTable::Unicode));
}

TEST(RtfConverter, TextOptionsReadUnicodeTextRightWhateverTheSource) {
    ConvertConfig config = Tables(CodeTable::TCVN3, CodeTable::TCVN3);
    config.allCaps = true;
    EXPECT_EQ(ConvertBody(R"(\f0 \u273?\'e2y \f4 \u273?\'e2y)", config),
              R"(\f0 \u272?\u194?Y \f4 \u272?\u194?Y)");
}

TEST(RtfConverter, KeepsControlWordsAndEscapesApart) {
    ConvertConfig config = Unchanged();
    config.removeMark = true;
    EXPECT_EQ(ConvertBody(R"(\b\'e1\b0\'e9)", config), R"(\b a\b0 e)");
    EXPECT_EQ(ConvertBody(R"({\'e1}\'e9)", config), R"({a}e)");
    EXPECT_EQ(ConvertBody(R"(\'e1\\\{\}b)", config), R"(a\\\{\}b)");
    // \uc0: the second letter follows a \uN that has no stand-in and no space.
    EXPECT_EQ(ConvertBody(R"({\uc0\u7879\'e1})", config), R"({\uc0 ea})");
    EXPECT_EQ(ConvertBody(R"({\uc0\u8364\'e1})", config), R"({\uc0\u8364 a})");
}

TEST(RtfConverter, WritesAsManyStandInsAsTheDocumentExpects) {
    const auto config = Tables(CodeTable::Unicode, CodeTable::VNIWindows);
    EXPECT_EQ(ConvertBody(R"(\u7879\'3ft)", config), R"(e\u228?t)");
    EXPECT_EQ(ConvertBody(R"({\uc2\u273 ??t}\u273 ?t)", config), R"({\uc2\u241??t}\u241?t)");
    EXPECT_EQ(ConvertBody(R"({\uc0\u273 t})", config), R"({\uc0\u241 t})");
    // A file without stand-ins must not lose the markup that follows.
    EXPECT_EQ(ConvertBody(R"(\u273\par\u273{\b x})", config), R"(\u241?\par\u241?{\b x})");
}

TEST(RtfConverter, OnlyDocumentTextChanges) {
    ConvertConfig config = Unchanged();
    config.allCaps = true;
    const std::string kept =
        R"({\info{\title abc}}{\stylesheet{\s0 Normal;}}{\*\generator abc;}{\pict\pngblip 89abcdef})"
        R"({\field{\*\fldinst HYPERLINK "http://abc"}{\fldrslt )";
    EXPECT_EQ(ConvertBody(kept + "abc}}", config), kept + "ABC}}");
    EXPECT_EQ(ConvertBody(R"({\pict\bin4 }a{b}abc)", config), R"({\pict\bin4 }a{b}ABC)");
    EXPECT_EQ(ConvertBody(R"({\f3 \'b7abc\u-4000?}abc)", config), R"({\f3 \'b7abc\u-4000?}ABC)");
    // Double-byte text: the second byte of a character can be a plain letter.
    EXPECT_EQ(ConvertBody(R"({\f6\'83a\'83\'61ab}ab)", config), R"({\f6\'83a\'83\'61AB}AB)");
}

TEST(RtfConverter, TextBoxesHeadersAndFootnotesAreConverted) {
    const auto config = Tables(CodeTable::VNIWindows, CodeTable::Unicode);
    EXPECT_EQ(ConvertBody(R"({\header a\'f9}{\shp{\*\shpinst{\sp{\sn a\'f9}}{\shptxt a\'f9}}}{\*\annotation a\'f9})", config),
              R"({\header \u225?}{\shp{\*\shpinst{\sp{\sn a\'f9}}{\shptxt \u225?}}}{\*\annotation \u225?})");

    ConvertConfig sentences = Unchanged();
    sentences.capsFirst = true;
    EXPECT_EQ(ConvertBody(R"(one{\footnote two. three.} four. five\par six\cell seven)", sentences),
              R"(One{\footnote Two. Three.} four. Five\par Six\cell Seven)");
}

TEST(RtfConverter, CharactersThatWouldReadAsLettersAreReported) {
    size_t lostCount = 0;
    // In a TCVN3 font the copyright sign is drawn as "â"; the euro sign stays itself.
    EXPECT_EQ(ConvertBody(R"(\'a9 \'80)", Tables(CodeTable::Unicode, CodeTable::TCVN3), &lostCount),
              R"(? \'80)");
    EXPECT_EQ(lostCount, 1u);
}

TEST(RtfConverter, EveryLetterSurvivesTheRoundTrip) {
    std::string body;
    for (const wchar_t letter : std::wstring(
             L"ÀÁẢÃẠĂẰẮẲẴẶÂẦẤẨẪẬĐÈÉẺẼẸÊỀẾỂỄỆÌÍỈĨỊÒÓỎÕỌÔỒỐỔỖỘƠỜỚỞỠỢÙÚỦŨỤƯỪỨỬỮỰỲÝỶỸỴ"
             L"àáảãạăằắẳẵặâầấẩẫậđèéẻẽẹêềếểễệìíỉĩịòóỏõọôồốổỗộơờớởỡợùúủũụưừứửữựỳýỷỹỵ")) {
        body += "\\u" + std::to_string(static_cast<int>(letter)) + "? a\\b o\\b0 ";
    }
    for (const CodeTable table : {CodeTable::VNIWindows, CodeTable::UnicodeCompound, CodeTable::VietnameseLocale}) {
        const auto there = RtfConverter::Convert(Document(body), Tables(CodeTable::Unicode, table));
        ASSERT_TRUE(there.has_value());
        EXPECT_EQ(there->lostCount, 0u);
        EXPECT_NE(there->bytes, Document(body));
        const auto back = RtfConverter::Convert(there->bytes, Tables(table, CodeTable::Unicode));
        ASSERT_TRUE(back.has_value());
        EXPECT_EQ(back->bytes, Document(body)) << static_cast<int>(table);
    }
}

TEST(RtfConverter, NothingChangesWithoutAReason) {
    const std::string body =
        R"(\f1 Vi\'ea\'f2t \u7879\'3f{\f2 a\hich\f2\'f9}\~\_\-\tab{\f3\'b7}{\f6\'83\'41}\'a9\par)";
    for (const CodeTable table : {CodeTable::Unicode, CodeTable::TCVN3, CodeTable::VNIWindows,
                                  CodeTable::UnicodeCompound, CodeTable::VietnameseLocale}) {
        size_t lostCount = 0;
        EXPECT_EQ(ConvertBody(body, Tables(table, table), &lostCount), body);
        EXPECT_EQ(lostCount, 0u);
    }
    EXPECT_FALSE(RtfConverter::Convert(Document(R"({\pict 00})"), Unchanged()).has_value());
}

TEST(RtfConverter, DamagedFilesAreHarmless) {
    const std::string whole = Document(
        R"(\f1 Vi\'ea\'f2t{\uc2\u7879 ??}{\pict\bin9 }}}}}}}}}}}{\*\x{\shptxt \u7879\'3f}}\'zz\u99999999999999999999)");
    for (size_t length = 0; length <= whole.size(); ++length) {
        (void)RtfConverter::Convert(whole.substr(0, length), Tables(CodeTable::Unicode, CodeTable::VNIWindows));
        (void)RtfConverter::Convert(whole.substr(length), Tables(CodeTable::VNIWindows, CodeTable::Unicode));
    }
    SUCCEED();
}

}  // namespace
}  // namespace NextKey
