// VKey - Lexicon Validation and Parsing Implementation
// SPDX-License-Identifier: GPL-3.0-only

#include "LexiconValidation.h"
#include "SpellExclusionCanonicalizer.h"
#include "core/Strings.h"
#include <algorithm>
#include <cwchar>
#include <iterator>
#include <sstream>
#include <unordered_set>

namespace NextKey {

namespace {

/// Localized message with its numbers filled in (all placeholders are %zu).
template <typename... Counts>
std::wstring FormatCounts(StringId id, Counts... counts) {
    wchar_t buffer[256] = {};
    std::swprintf(buffer, std::size(buffer), S(id), counts...);
    return buffer;
}

std::wstring FormatLinePrefix(size_t lineNum) {
    if (lineNum > 0) {
        return FormatCounts(StringId::LEXICON_LINE_PREFIX, lineNum);
    }
    return L"";
}

bool CanonicalizeUserWord(
    const std::wstring& input,
    size_t lineNum,
    std::wstring& outUtf16,
    LexiconValidationResult& outResult) {
    outResult = {};

    std::u32string u32;
    if (!SpellExclusionCanonicalizer::Utf16ToUtf32(input, u32)) {
        outResult.ok = false;
        outResult.errorLine = lineNum;
        outResult.errorMessage = FormatLinePrefix(lineNum) +
            S(StringId::LEXICON_WORD_BAD_SURROGATE);
        return false;
    }

    u32 = SpellExclusionCanonicalizer::TrimWhitespace(u32);
    if (u32.empty()) {
        outResult.ok = false;
        outResult.errorLine = lineNum;
        outResult.errorMessage = FormatLinePrefix(lineNum) +
            S(StringId::LEXICON_WORD_EMPTY);
        return false;
    }

    for (uint32_t scalar : u32) {
        if (SpellExclusionCanonicalizer::IsUnicodeWhitespace(scalar)) {
            outResult.ok = false;
            outResult.errorLine = lineNum;
            outResult.errorMessage = FormatLinePrefix(lineNum) +
                S(StringId::LEXICON_WORD_WHITESPACE);
            return false;
        }
        if (SpellExclusionCanonicalizer::IsUnicodeControl(scalar)) {
            outResult.ok = false;
            outResult.errorLine = lineNum;
            outResult.errorMessage = FormatLinePrefix(lineNum) +
                S(StringId::LEXICON_WORD_CONTROL_CHAR);
            return false;
        }
        if (scalar == 0xFFFD) {
            outResult.ok = false;
            outResult.errorLine = lineNum;
            outResult.errorMessage = FormatLinePrefix(lineNum) +
                S(StringId::LEXICON_WORD_BAD_UNICODE);
            return false;
        }
    }

    if (u32.size() > kMaxUserDictWordScalars) {
        outResult.ok = false;
        outResult.errorLine = lineNum;
        outResult.errorMessage = FormatLinePrefix(lineNum) +
            FormatCounts(StringId::LEXICON_WORD_TOO_LONG, kMaxUserDictWordScalars, u32.size());
        return false;
    }

    std::wstring utf16;
    if (!SpellExclusionCanonicalizer::Utf32ToUtf16(u32, utf16)) {
        outResult.ok = false;
        outResult.errorLine = lineNum;
        outResult.errorMessage = FormatLinePrefix(lineNum) +
            S(StringId::LEXICON_WORD_CONVERT_FAILED);
        return false;
    }

    std::vector<uint16_t> u16Units(utf16.begin(), utf16.end());
    std::vector<uint16_t> nfc1;
    if (!SpellExclusionCanonicalizer::NormalizeNfcUtf16(u16Units, nfc1)) {
        nfc1 = u16Units;
    }

    std::vector<uint16_t> lower;
    if (!SpellExclusionCanonicalizer::ToLowercaseUtf16(nfc1, lower)) {
        lower = nfc1;
    }

    std::vector<uint16_t> nfc2;
    if (!SpellExclusionCanonicalizer::NormalizeNfcUtf16(lower, nfc2)) {
        nfc2 = lower;
    }

    std::wstring finalUtf16(nfc2.begin(), nfc2.end());
    std::u32string finalU32;
    if (!SpellExclusionCanonicalizer::Utf16ToUtf32(finalUtf16, finalU32)) {
        outResult.ok = false;
        outResult.errorLine = lineNum;
        outResult.errorMessage = FormatLinePrefix(lineNum) +
            S(StringId::LEXICON_WORD_NORMALIZE_FAILED);
        return false;
    }

    if (finalU32.empty()) {
        outResult.ok = false;
        outResult.errorLine = lineNum;
        outResult.errorMessage = FormatLinePrefix(lineNum) +
            S(StringId::LEXICON_WORD_EMPTY);
        return false;
    }

    if (finalU32.size() > kMaxUserDictWordScalars) {
        outResult.ok = false;
        outResult.errorLine = lineNum;
        outResult.errorMessage = FormatLinePrefix(lineNum) +
            FormatCounts(StringId::LEXICON_WORD_TOO_LONG_NORMALIZED, kMaxUserDictWordScalars);
        return false;
    }

    outUtf16 = std::move(finalUtf16);
    return true;
}

std::vector<std::string> SplitLines(std::string_view text) {
    std::vector<std::string> lines;
    std::string current;
    for (char ch : text) {
        if (ch == '\r') continue;
        if (ch == '\n') {
            lines.push_back(std::move(current));
            current.clear();
        } else {
            current.push_back(ch);
        }
    }
    if (!current.empty() || (!text.empty() && text.back() == '\n')) {
        lines.push_back(std::move(current));
    }
    return lines;
}

} // namespace

LexiconValidationResult LexiconValidator::ValidateUserDictWord(
    const std::wstring& word,
    size_t lineNum,
    std::wstring* outNormalized) {
    LexiconValidationResult res;
    std::wstring normalized;
    if (CanonicalizeUserWord(word, lineNum, normalized, res)) {
        if (outNormalized) *outNormalized = std::move(normalized);
    }
    return res;
}

LexiconValidationResult LexiconValidator::ValidateSpellExclusionWord(
    const std::wstring& word,
    size_t lineNum,
    std::wstring* outNormalized) {
    LexiconValidationResult res;
    std::u32string u32;
    if (!SpellExclusionCanonicalizer::Utf16ToUtf32(word, u32)) {
        res.ok = false;
        res.errorLine = lineNum;
        res.errorMessage = FormatLinePrefix(lineNum) +
            S(StringId::LEXICON_WORD_BAD_SURROGATE);
        return res;
    }

    u32 = SpellExclusionCanonicalizer::TrimWhitespace(u32);
    std::string utf8;
    std::wstring utf16;
    SpellExclusionError err;
    if (!SpellExclusionCanonicalizer::NormalizeAndValidate(u32, lineNum, utf8, utf16, err)) {
        res.ok = false;
        res.errorLine = lineNum;
        if (err.kind == SpellExclusionErrorKind::TooShort) {
            res.errorMessage = FormatLinePrefix(lineNum) +
                S(StringId::LEXICON_EXCL_TOO_SHORT);
        } else if (err.kind == SpellExclusionErrorKind::TooLong) {
            res.errorMessage = FormatLinePrefix(lineNum) +
                S(StringId::LEXICON_EXCL_TOO_LONG);
        } else {
            res.errorMessage = FormatLinePrefix(lineNum) +
                S(StringId::LEXICON_EXCL_BAD_CHAR);
        }
        return res;
    }

    if (outNormalized) *outNormalized = std::move(utf16);
    return res;
}

LexiconImportResult LexiconValidator::ParseAndValidateUserDictText(
    std::string_view utf8Content,
    const std::vector<std::wstring>* existingEntries,
    bool appendMode) {
    LexiconImportResult result;
    std::vector<std::string> rawLines = SplitLines(utf8Content);

    std::vector<std::wstring> parsedWords;
    for (size_t i = 0; i < rawLines.size(); ++i) {
        const size_t lineNum = i + 1;
        std::u32string u32;
        if (!SpellExclusionCanonicalizer::Utf8ToUtf32(rawLines[i], u32)) {
            result.validation.ok = false;
            result.validation.errorLine = lineNum;
            result.validation.errorMessage = FormatLinePrefix(lineNum) +
                S(StringId::LEXICON_LINE_NOT_UTF8);
            return result;
        }

        u32 = SpellExclusionCanonicalizer::TrimWhitespace(u32);
        if (u32.empty() || u32[0] == U'#') {
            continue; // Ignore blank lines and '#' comments (';' is NOT valid — Rust rejects it)
        }

        std::wstring lineUtf16;
        if (!SpellExclusionCanonicalizer::Utf32ToUtf16(u32, lineUtf16)) {
            result.validation.ok = false;
            result.validation.errorLine = lineNum;
            result.validation.errorMessage = FormatLinePrefix(lineNum) +
                S(StringId::LEXICON_LINE_DECODE_FAILED);
            return result;
        }

        std::wstring normalized;
        auto val = ValidateUserDictWord(lineUtf16, lineNum, &normalized);
        if (!val.Succeeded()) {
            result.validation = val;
            return result;
        }
        parsedWords.push_back(std::move(normalized));
    }

    std::vector<std::wstring> combined;
    std::unordered_set<std::wstring> seen;

    if (appendMode && existingEntries) {
        for (const auto& w : *existingEntries) {
            if (seen.insert(w).second) {
                combined.push_back(w);
            }
        }
    }

    size_t added = 0;
    size_t dupes = 0;
    for (auto& w : parsedWords) {
        if (seen.insert(w).second) {
            combined.push_back(std::move(w));
            ++added;
        } else {
            ++dupes;
        }
    }

    if (combined.size() > kMaxUserDictEntries) {
        result.validation.ok = false;
        result.validation.errorLine = 0;
        result.validation.errorMessage =
            FormatCounts(StringId::LEXICON_DICT_TOO_MANY, kMaxUserDictEntries, combined.size());
        return result;
    }

    // Check total UTF-16 units
    size_t totalUtf16 = 0;
    for (const auto& w : combined) {
        totalUtf16 += w.size();
    }
    if (totalUtf16 > kMaxUserDictUtf16Units) {
        result.validation.ok = false;
        result.validation.errorLine = 0;
        result.validation.errorMessage =
            FormatCounts(StringId::LEXICON_DICT_TOO_LARGE, kMaxUserDictUtf16Units);
        return result;
    }

    // Persistence order: sort alphabetically by UTF-8 bytes to match Rust
    std::vector<std::pair<std::string, std::wstring>> pairs;
    pairs.reserve(combined.size());
    for (auto& w : combined) {
        std::u32string u32;
        (void)SpellExclusionCanonicalizer::Utf16ToUtf32(w, u32);
        std::string u8;
        (void)SpellExclusionCanonicalizer::Utf32ToUtf8(u32, u8);
        pairs.emplace_back(std::move(u8), std::move(w));
    }
    std::sort(pairs.begin(), pairs.end(), [](const auto& a, const auto& b) {
        return a.first < b.first;
    });

    result.entries.clear();
    result.entries.reserve(pairs.size());
    for (auto& p : pairs) {
        result.entries.push_back(std::move(p.second));
    }
    result.addedCount = added;
    result.duplicateCount = dupes;
    return result;
}

LexiconImportResult LexiconValidator::ParseAndValidateSpellExclusionsText(
    std::string_view utf8Content,
    const std::vector<std::wstring>* existingEntries,
    bool appendMode) {
    LexiconImportResult result;
    std::vector<std::string> rawLines = SplitLines(utf8Content);

    std::vector<std::wstring> parsedExclusions;
    for (size_t i = 0; i < rawLines.size(); ++i) {
        const size_t lineNum = i + 1;
        std::u32string u32;
        if (!SpellExclusionCanonicalizer::Utf8ToUtf32(rawLines[i], u32)) {
            result.validation.ok = false;
            result.validation.errorLine = lineNum;
            result.validation.errorMessage = FormatLinePrefix(lineNum) +
                S(StringId::LEXICON_LINE_NOT_UTF8);
            return result;
        }

        u32 = SpellExclusionCanonicalizer::TrimWhitespace(u32);
        if (u32.empty() || u32[0] == U';' || u32[0] == U'#') {
            continue;
        }

        std::wstring lineUtf16;
        if (!SpellExclusionCanonicalizer::Utf32ToUtf16(u32, lineUtf16)) {
            result.validation.ok = false;
            result.validation.errorLine = lineNum;
            result.validation.errorMessage = FormatLinePrefix(lineNum) +
                S(StringId::LEXICON_LINE_DECODE_FAILED);
            return result;
        }

        std::wstring normalized;
        auto val = ValidateSpellExclusionWord(lineUtf16, lineNum, &normalized);
        if (!val.Succeeded()) {
            result.validation = val;
            return result;
        }
        parsedExclusions.push_back(std::move(normalized));
    }

    std::vector<std::wstring> candidateList;
    if (appendMode && existingEntries) {
        candidateList = *existingEntries;
    }
    size_t added = 0;
    size_t dupes = 0;
    for (const auto& w : parsedExclusions) {
        if (std::find(candidateList.begin(), candidateList.end(), w) == candidateList.end()) {
            candidateList.push_back(w);
            ++added;
        } else {
            ++dupes;
        }
    }

    auto canonical = SpellExclusionCanonicalizer::Canonicalize(candidateList);
    if (!canonical.Succeeded()) {
        result.validation.ok = false;
        result.validation.errorLine = 0;
        if (canonical.error.kind == SpellExclusionErrorKind::TooManyEntries) {
            result.validation.errorMessage =
                FormatCounts(StringId::LEXICON_EXCL_TOO_MANY, kMaxSpellExclusionRows, canonical.error.count);
        } else {
            result.validation.errorMessage = canonical.error.message;
        }
        return result;
    }

    result.entries = std::move(canonical.entries);
    result.addedCount = added;
    result.duplicateCount = dupes;
    return result;
}

std::vector<std::wstring> LexiconValidator::KeepWordsAddedElsewhere(
    std::vector<std::wstring> edited,
    const std::vector<std::wstring>& base,
    const std::vector<std::wstring>& disk) {
    std::unordered_set<std::wstring> known(base.begin(), base.end());
    known.insert(edited.begin(), edited.end());
    for (const auto& word : disk) {
        if (edited.size() >= kMaxUserDictEntries) break;
        if (known.insert(word).second) edited.push_back(word);
    }
    return edited;
}

std::string LexiconValidator::FormatUserDictText(
    const std::vector<std::wstring>& entries) {
    std::ostringstream ss;
    ss << "# VKey User Dictionary\n# One word per line\n";
    for (const auto& w : entries) {
        std::u32string u32;
        (void)SpellExclusionCanonicalizer::Utf16ToUtf32(w, u32);
        std::string u8;
        (void)SpellExclusionCanonicalizer::Utf32ToUtf8(u32, u8);
        ss << u8 << "\n";
    }
    return ss.str();
}

std::string LexiconValidator::FormatSpellExclusionsText(
    const std::vector<std::wstring>& entries) {
    std::ostringstream ss;
    ss << "# VKey Spell Exclusions\n# One exclusion prefix per line (max 8)\n";
    for (const auto& w : entries) {
        std::u32string u32;
        (void)SpellExclusionCanonicalizer::Utf16ToUtf32(w, u32);
        std::string u8;
        (void)SpellExclusionCanonicalizer::Utf32ToUtf8(u32, u8);
        ss << u8 << "\n";
    }
    return ss.str();
}

}  // namespace NextKey
