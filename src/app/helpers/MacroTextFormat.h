// VKey - Macro import/export text format
// SPDX-License-Identifier: GPL-3.0-only
//
// OpenKey's format is one `key:value` per line with ';' comments, which cannot
// express a key that contains ':' or starts with a comment character. Such keys
// are backslash-escaped and the file is marked; a file without the mark is read
// exactly as OpenKey writes it.

#pragma once

#include <cstddef>
#include <istream>
#include <iterator>
#include <map>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

#include "app/helpers/AppHelpers.h"
#include "core/WinStrings.h"
#include "core/config/ConfigManager.h"

namespace NextKey {

inline constexpr std::string_view kMacroFileHeader =
    ";Compatible OpenKey Macro Data file*** version=1 ***\n";
inline constexpr std::string_view kMacroEscapeMark = ";VKey escaped-keys=1";

[[nodiscard]] inline bool MacroKeyNeedsEscape(std::string_view key) noexcept {
    return key.find_first_of(":\\") != std::string_view::npos ||
           (!key.empty() && (key.front() == ';' || key.front() == '#'));
}

/// `entries` is any range of UTF-8 (key, value) pairs.
template <typename Entries>
[[nodiscard]] std::string FormatMacroText(const Entries& entries) {
    std::string body;
    bool escaped = false;
    for (const auto& [key, value] : entries) escaped = escaped || MacroKeyNeedsEscape(key);
    for (const auto& [key, value] : entries) {
        for (size_t i = 0; i < key.size(); ++i) {
            const char ch = key[i];
            const bool comment = i == 0 && (ch == ';' || ch == '#');
            if (escaped && (comment || ch == ':' || ch == '\\')) body += '\\';
            body += ch;
        }
        body += ':';
        body += value;
        body += '\n';
    }
    std::string text(kMacroFileHeader);
    if (escaped) {
        text += kMacroEscapeMark;
        text += '\n';
    }
    return text + body;
}

[[nodiscard]] inline std::optional<std::pair<std::string, std::string>> SplitMacroLine(
    const std::string& line, bool escaped) {
    std::string key;
    size_t i = 0;
    for (; i < line.size() && line[i] != ':'; ++i) {
        if (escaped && line[i] == '\\' && i + 1 < line.size()) ++i;
        key += line[i];
    }
    if (i >= line.size() || key.empty() || i + 1 == line.size()) return std::nullopt;
    if (HasControlChar(key)) return std::nullopt;
    return std::pair{std::move(key), line.substr(i + 1)};
}

/// Calls handler(key, value) in UTF-8 for every well-formed entry.
template <typename Handler>
void ParseMacroText(std::istream& input, Handler handler) {
    const std::string text{std::istreambuf_iterator<char>(input), {}};
    const size_t mark = text.find(kMacroEscapeMark);
    const bool escaped = mark != std::string::npos && mark > 0 && text[mark - 1] == '\n';
    std::istringstream lines(text);
    ParseConfigLines(lines, [&](const std::string& line) {
        if (auto entry = SplitMacroLine(line, escaped)) {
            handler(std::move(entry->first), std::move(entry->second));
        }
    });
}

#ifdef _WIN32
using MacroMap = std::unordered_map<std::wstring, std::wstring>;

/// Adds every entry the config can store to `macros` and returns how many it read.
[[nodiscard]] inline size_t ImportMacros(std::istream& input, MacroMap& macros) {
    size_t count = 0;
    ParseMacroText(input, [&](const std::string& key, const std::string& value) {
        std::wstring wideKey = Utf8ToWide(key);
        std::wstring wideValue = Utf8ToWide(value);
        if (!ConfigManager::IsMacroWithinLimits(wideKey, wideValue)) return;
        macros[std::move(wideKey)] = std::move(wideValue);
        ++count;
    });
    return count;
}

[[nodiscard]] inline std::string ExportMacros(const MacroMap& macros) {
    const std::map<std::wstring, std::wstring> sorted(macros.begin(), macros.end());
    std::vector<std::pair<std::string, std::string>> entries;
    entries.reserve(sorted.size());
    for (const auto& [key, value] : sorted) {
        entries.emplace_back(WideToUtf8(key), WideToUtf8(value));
    }
    return FormatMacroText(entries);
}
#endif

}  // namespace NextKey
