// VKey - Bytes <-> text for the files VKey converts and imports
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "core/config/TypingConfig.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

namespace NextKey::TextFileCodec {

struct DecodedText {
    std::wstring text;     // Unicode, without the BOM
    bool utf8Bom = false;  // pass to Encode so a Unicode file keeps its BOM
};

/// Reads a file written in `table`. A BOM (UTF-8, UTF-16 LE/BE) decides how the
/// bytes become text; without one, Unicode tables are UTF-8 and legacy tables are
/// one byte per unit, where bytes the table does not define are Windows-1252.
[[nodiscard]] DecodedText Decode(std::string_view bytes, CodeTable table);

struct EncodedText {
    std::string bytes;
    size_t lostCount = 0;  // characters the table cannot hold, written as '?'
};

/// Writes Unicode text in `table`: UTF-8 for Unicode tables, bytes for legacy ones.
/// `utf8Bom` only matters for Unicode tables.
[[nodiscard]] EncodedText Encode(const std::wstring& text, CodeTable table, bool utf8Bom = false);

/// Any file with a BOM as plain UTF-8; bytes without a BOM are returned unchanged.
[[nodiscard]] std::string ToUtf8(std::string_view bytes);

/// False for files such as Word or PDF documents.
[[nodiscard]] bool IsPlainText(std::string_view bytes) noexcept;

/// The character of a Windows-1252 byte.
[[nodiscard]] wchar_t FromCp1252(uint8_t byte) noexcept;

}  // namespace NextKey::TextFileCodec
