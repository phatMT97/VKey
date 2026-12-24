// VKey - Code Table Converter
// Copyright (c) 2024-2026 PhatMT. All rights reserved.
// SPDX-License-Identifier: GPL-3.0-only
//
// Converts Unicode Vietnamese characters to legacy encodings
// (TCVN3, VNI Windows, Unicode Compound, CP 1258).

#pragma once

#include "core/config/TypingConfig.h"
#include <array>
#include <cstdint>
#include <string>

namespace NextKey {

/// Result of encoding a single Unicode character.
/// For single-byte encodings (TCVN3), count=1.
/// For multi-unit encodings (VNI, Compound, CP1258), count may be 1 or 2.
struct EncodedChar {
    wchar_t units[2] = {0, 0};  // units[0] = primary, units[1] = secondary (0 if none)
    uint8_t count = 1;           // 1 or 2 output units
};

namespace CodeTableConverter {

/// Convert a single Unicode character to its encoded form for the given code table.
/// For CodeTable::Unicode, returns the character as-is (1 unit, zero overhead).
/// For non-Vietnamese characters (ASCII, spaces, digits), returns as-is in all tables.
[[nodiscard]] EncodedChar ConvertChar(wchar_t ch, CodeTable table) noexcept;

/// True when `table` has a code of its own for `ch`. ConvertChar returns every
/// other character unchanged, which looks the same as a letter stored as itself.
[[nodiscard]] bool HasCode(wchar_t ch, CodeTable table) noexcept;

/// True when text in this table needs Unicode storage (a UTF-8 file). The other
/// tables fit one byte per unit.
[[nodiscard]] constexpr bool IsUnicodeText(CodeTable table) noexcept {
    return table == CodeTable::Unicode || table == CodeTable::UnicodeCompound;
}

/// Codes 0x80-0xFF that spell Vietnamese in a one-byte table, as a letter or as the mark
/// after one. Any other character written with them would read back as Vietnamese.
/// All false for Unicode tables.
[[nodiscard]] std::array<bool, 256> LetterCodes(CodeTable table) noexcept;

/// Decode an encoded string back to Unicode.
[[nodiscard]] std::wstring DecodeString(const std::wstring& input, CodeTable from) noexcept;

/// Encode a Unicode string to the given code table.
[[nodiscard]] std::wstring EncodeString(const std::wstring& input, CodeTable to) noexcept;

/// Remove all Vietnamese diacritics (tones + modifiers), e.g. "Việt" → "Viet".
[[nodiscard]] std::wstring RemoveDiacritics(const std::wstring& input) noexcept;

/// Vietnamese-aware uppercase conversion.
[[nodiscard]] std::wstring ToUpper(const std::wstring& input) noexcept;

/// Vietnamese-aware lowercase conversion.
[[nodiscard]] std::wstring ToLower(const std::wstring& input) noexcept;

/// Capitalize sentence initials while preserving other casing. Punctuation is
/// a sentence boundary only when followed by whitespace; line breaks always are.
[[nodiscard]] std::wstring ToSentenceCase(const std::wstring& input) noexcept;

/// Capitalize first letter of each word, lowercasing the rest.
[[nodiscard]] std::wstring ToTitleCase(const std::wstring& input) noexcept;

}  // namespace CodeTableConverter

}  // namespace NextKey
