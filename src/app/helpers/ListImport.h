// VKey - Applying an imported text file to a list
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "core/TextFileCodec.h"

#include <sstream>
#include <string>
#include <string_view>
#include <utility>

#ifdef _WIN32
#include "app/helpers/ImportModePrompt.h"
#include "app/helpers/TextFileIO.h"
#endif

namespace NextKey {

/// Merges an imported file into `list`, or replaces the list with it.
/// `parse(std::istream&, List&)` gets the file as UTF-8 and returns how many valid
/// entries it read. With none, `list` stays as it is and the result is false: a file
/// of the wrong kind must not wipe it.
template <typename List, typename Parse>
[[nodiscard]] bool ApplyListImport(std::string_view bytes, bool replace, List& list, Parse parse) {
    std::istringstream text(TextFileCodec::ToUtf8(bytes));
    List updated = replace ? List{} : list;
    if (parse(text, updated) == 0) return false;
    list = std::move(updated);
    return true;
}

#ifdef _WIN32
/// ApplyListImport for the file the user picked. When nothing was imported it says why
/// and returns false.
template <typename List, typename Parse>
[[nodiscard]] bool ImportListFile(HWND owner, const std::wstring& path, ImportMode mode,
                                  List& list, Parse parse) {
    const auto bytes = ReadFileBytes(path);
    if (!bytes) {
        MessageBoxW(owner, S(StringId::IMPORT_FILE_OPEN_FAILED), L"VKey", MB_OK | MB_ICONERROR);
        return false;
    }
    if (!ApplyListImport(*bytes, mode == ImportMode::Replace, list, parse)) {
        ShowNothingImported(owner);
        return false;
    }
    return true;
}
#endif

}  // namespace NextKey
