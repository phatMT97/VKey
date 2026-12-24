// VKey Classic - Message loop shared by every Classic sub-dialog
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "app/helpers/AppHelpers.h"

#include <Windows.h>
#include <commctrl.h>

namespace NextKey::Classic {

inline constexpr UINT_PTR kModalOwnerSubclassId = 0x564B4D4F;  // "VKMO"

inline LRESULT CALLBACK ModalOwnerProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam,
                                       UINT_PTR id, DWORD_PTR owner) {
    // Windows picks the next active window while hiding this one. The owner has to
    // be enabled again by then, or focus jumps to another application.
    if (msg == WM_WINDOWPOSCHANGING) {
        const UINT flags = reinterpret_cast<const WINDOWPOS*>(lParam)->flags;
        if (flags & SWP_HIDEWINDOW) EnableWindow(reinterpret_cast<HWND>(owner), TRUE);
        if (flags & SWP_SHOWWINDOW) EnableWindow(reinterpret_cast<HWND>(owner), FALSE);
    }
    if (msg == WM_NCDESTROY) RemoveWindowSubclass(hwnd, ModalOwnerProc, id);
    return DefSubclassProc(hwnd, msg, wParam, lParam);
}

/// Brings this process's window of `className`, or the box it is waiting on, to the
/// front. False when there is none. For dialogs that the tray can open a second time.
[[nodiscard]] inline bool RaiseIfOpen(const wchar_t* className) noexcept {
    HWND hwnd = nullptr;
    while ((hwnd = FindWindowExW(nullptr, hwnd, className, nullptr)) != nullptr) {
        DWORD processId = 0;
        GetWindowThreadProcessId(hwnd, &processId);
        if (processId != GetCurrentProcessId()) continue;
        FocusExistingWindow(GetLastActivePopup(hwnd));
        return true;
    }
    return false;
}

[[nodiscard]] inline bool IsKeystroke(UINT msg) noexcept {
    return msg == WM_KEYDOWN || msg == WM_KEYUP || msg == WM_SYSKEYDOWN || msg == WM_SYSKEYUP;
}

/// Runs until `dialog` is destroyed, with `owner` (may be null) disabled.
/// With `rawKeys` the dialog gets Tab, Enter, Esc and Alt itself; otherwise
/// IsDialogMessage uses them for navigation.
///
/// Sub-dialogs must not end their loop with PostQuitMessage: the owner runs its
/// own loop on this thread, and a WM_QUIT meant for one could end the other,
/// leaving a loop with no window that blocked Settings from ever opening again.
inline void RunModalLoop(HWND dialog, HWND owner, bool rawKeys = false) {
    if (owner && IsWindowEnabled(owner) &&
        SetWindowSubclass(dialog, ModalOwnerProc, kModalOwnerSubclassId,
                          reinterpret_cast<DWORD_PTR>(owner))) {
        EnableWindow(owner, FALSE);
    } else {
        owner = nullptr;
    }

    MSG msg{};
    while (IsWindow(dialog)) {
        const BOOL result = GetMessageW(&msg, nullptr, 0, 0);
        if (result <= 0) {
            // The thread is shutting down: pass the quit on to the outer loop.
            DestroyWindow(dialog);
            if (result == 0) PostQuitMessage(static_cast<int>(msg.wParam));
            break;
        }
        if ((rawKeys && IsKeystroke(msg.message)) || !IsDialogMessageW(dialog, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }

    if (owner && IsWindow(owner)) EnableWindow(owner, TRUE);
}

}  // namespace NextKey::Classic
