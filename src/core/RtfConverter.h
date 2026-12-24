// VKey - Code table conversion inside RTF documents
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "core/config/TypingConfig.h"

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>

namespace NextKey::RtfConverter {

/// True for an RTF document, whatever the file is called.
[[nodiscard]] bool IsRtf(std::string_view bytes) noexcept;

struct Result {
    std::string bytes;
    size_t lostCount = 0;      // characters the target table cannot hold, written as '?'
    bool wrongSource = false;  // there are Vietnamese letters, and none is in the source table
};

/// Rewrites the text of an RTF document with the code tables and options of `config`
/// and copies every other byte, so all formatting stays, fonts included.
/// One document can mix tables, and the fonts tell them apart: only text in a font of the
/// source table is converted, or, when there is none, text in the ordinary fonts. Text with
/// Unicode letters is never read as TCVN3 or VNI, whatever its font.
/// nullopt when the document has no text.
[[nodiscard]] std::optional<Result> Convert(std::string_view rtf, const ConvertConfig& config);

}  // namespace NextKey::RtfConverter
