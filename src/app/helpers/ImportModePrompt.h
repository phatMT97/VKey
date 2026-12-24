// VKey - Messages shared by every import: "append or replace?" and "nothing was read"
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "core/Strings.h"

#include <windows.h>
#include <commctrl.h>

#include <iterator>

namespace NextKey {

enum class ImportMode { Cancel, Append, Replace };

/// Asks how an imported file should be merged into the list already on screen.
/// A plain MessageBox cannot ask this: its Yes/No buttons follow the Windows
/// display language and say nothing about which one wipes the list (#288).
[[nodiscard]] inline ImportMode AskImportMode(HWND owner) noexcept {
    constexpr int kAppendButtonId = 100;
    constexpr int kReplaceButtonId = 101;

    const TASKDIALOG_BUTTON buttons[] = {
        {kAppendButtonId, S(StringId::IMPORT_MODE_APPEND)},
        {kReplaceButtonId, S(StringId::IMPORT_MODE_REPLACE)},
        {IDCANCEL, S(StringId::IMPORT_MODE_CANCEL)},
    };

    TASKDIALOGCONFIG dialog{};
    dialog.cbSize = sizeof(dialog);
    dialog.hwndParent = owner;
    dialog.dwFlags = TDF_ALLOW_DIALOG_CANCELLATION;
    dialog.pszWindowTitle = L"VKey";
    dialog.pszMainInstruction = S(StringId::IMPORT_MODE_PROMPT);
    dialog.pButtons = buttons;
    dialog.cButtons = static_cast<UINT>(std::size(buttons));
    dialog.nDefaultButton = kAppendButtonId;

    int button = IDCANCEL;
    if (FAILED(::TaskDialogIndirect(&dialog, &button, nullptr, nullptr))) {
        return ImportMode::Cancel;
    }
    if (button == kAppendButtonId) return ImportMode::Append;
    if (button == kReplaceButtonId) return ImportMode::Replace;
    return ImportMode::Cancel;
}

inline void ShowNothingImported(HWND owner) noexcept {
    MessageBoxW(owner, S(StringId::IMPORT_NOTHING_VALID), L"VKey", MB_OK | MB_ICONWARNING);
}

}  // namespace NextKey
