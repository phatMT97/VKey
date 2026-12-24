// VKey - Path string helpers
// SPDX-License-Identifier: GPL-3.0-only
//
// Tiny cross-platform path-splitting helper. Lives in src/core so it is covered
// by the Linux VKeyTests target — the src/app inline copies (e.g.
// ExcludedAppsDialog::addApp's classifier-key normalization, #209) are Win32-only
// and were untestable; route the security-relevant ones through here instead.
//
// Handles BOTH separators ('\\' and '/') so a forward-slash path (browsed UNC,
// typed unix-style path) normalizes the same as a backslash one. No <filesystem>
// dependency — a plain find_last_of is faster and avoids std::filesystem's
// locale/edge-case surface for this trivial split.

#pragma once

#include <algorithm>
#include <cwctype>
#include <string>
#include <string_view>

namespace NextKey {

/// Last path component (file name) of `path`. Returns the whole string when
/// there is no separator (it already IS the basename). A trailing separator
/// yields an empty basename ("C:\\dir\\" -> "").
[[nodiscard]] inline std::wstring PathBasename(const std::wstring& path) noexcept {
    const auto slash = path.find_last_of(L"\\/");
    return (slash == std::wstring::npos) ? path : path.substr(slash + 1);
}

/// The app's file name in text a user typed or pasted: a name, or a path that may be
/// quoted (Explorer's "Copy as path") and followed by arguments (a shortcut's target).
[[nodiscard]] inline std::wstring AppNameFromInput(const std::wstring& input) {
    const auto start = input.find_first_not_of(L" \t\r\n\"");
    if (start == std::wstring::npos) return {};
    // A file name cannot contain a quote, so the next one ends the path.
    std::wstring path = input.substr(start, input.find(L'"', start) - start);
    path.erase(path.find_last_not_of(L" \t\r\n") + 1);
    if (input.find(L'"') > start) {
        // Not quoted: the first ".exe" that ends a word is the last thing before the arguments.
        std::wstring words = path + L' ';
        for (wchar_t& ch : words) ch = static_cast<wchar_t>(std::towlower(ch));
        const auto extension = words.find(L".exe ");
        if (extension != std::wstring::npos) path.erase(extension + 4);
    }
    return PathBasename(path);
}

/// True when `name` can be the file name of a program: it has an extension and none of the
/// characters that Windows forbids. Few lines of prose or of a config file pass.
[[nodiscard]] inline bool IsProgramFileName(std::wstring_view name) noexcept {
    constexpr size_t kMaxExtensionLength = 4;
    const auto dot = name.rfind(L'.');
    if (dot == std::wstring_view::npos || dot == 0) return false;
    const std::wstring_view extension = name.substr(dot + 1);
    const auto isLetter = [](wchar_t ch) {
        return (ch >= L'a' && ch <= L'z') || (ch >= L'A' && ch <= L'Z');
    };
    const auto isDigit = [](wchar_t ch) { return ch >= L'0' && ch <= L'9'; };
    return !extension.empty() && extension.size() <= kMaxExtensionLength &&
           isLetter(extension.front()) &&
           std::all_of(extension.begin(), extension.end(),
                       [&](wchar_t ch) { return isLetter(ch) || isDigit(ch); }) &&
           name.find_first_of(L"<>:\"/\\|?*") == std::wstring_view::npos;
}

}  // namespace NextKey
