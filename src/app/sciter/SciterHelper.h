// VKey - Sciter Window Helper
// SPDX-License-Identifier: GPL-3.0-only
//
// Utilities for Sciter window effects: DWM blur, acrylic, window dragging.
// Dark mode utilities are in system/DarkModeHelper.h

#pragma once
#include <windows.h>
#include <cstdint>
#include <cstdio>
#include <string>

namespace NextKey {

/// Blur mode for Sciter windows
enum class BlurMode {
    Solid = 0,   // No blur effect
    Blur = 1     // DWM blur/acrylic effect
};

/// DWM accent state values (undocumented Windows API)
enum class AccentState : int {
    Disabled = 0,
    BlurBehind = 3,
    AcrylicBlurBehind = 4,
    HostBackdrop = 5
};

/// DWM accent policy structure (for SetWindowCompositionAttribute)
struct AccentPolicy {
    int AccentState;
    int AccentFlags;
    int GradientColor;
    int AnimationId;
};

/// DWM window composition attribute data
struct WindowCompositionAttribData {
    int Attrib;
    void* pvData;
    size_t cbData;
};

/// Undocumented DWM constants
namespace DwmConstants {
    constexpr int WCA_ACCENT_POLICY = 19;
    constexpr DWORD DWMWA_WINDOW_CORNER_PREFERENCE = 33;
    constexpr int DWMWCP_ROUND = 2;
}

/// Default dimensions for title bar drag handling
namespace TitleBarDefaults {
    constexpr int HEIGHT = 40;
    constexpr int BUTTONS_WIDTH = 80;
}

/// Win10 CSS frame geometry.
/// `.container` on Win10 (see shared/theme.css) adds `margin: 12px` + `border: 1px`
/// to define the window edge (Win11 uses DWMWCP_ROUND instead). Window-sizing
/// code must compensate so the HWND covers the shadow+border; drag-zone code
/// must shift to skip the margin. One definition here — don't re-hardcode.
namespace Win10Frame {
    constexpr int CSS_MARGIN = 12;   // .container margin on each side
    constexpr int CSS_BORDER = 1;    // .container 1px border
    constexpr int FRAME_OFFSET = CSS_MARGIN + CSS_BORDER;   // margin + border (per side)
    constexpr int FRAME_SIZE_ADD = 2 * CSS_MARGIN;          // width/height padding total
}

namespace SciterHelper {

    constexpr const wchar_t* BASE_RGB_DARK = L"18, 20, 28";
    constexpr const wchar_t* BASE_RGB_LIGHT = L"244, 245, 247";

    [[nodiscard]] inline std::wstring FormatBackgroundColor(bool dark, double opacity) {
        wchar_t buf[64];
        swprintf_s(buf, L"rgba(%ls, %.2f)", dark ? BASE_RGB_DARK : BASE_RGB_LIGHT, opacity);
        return buf;
    }

    /**
     * Enable DWM blur/acrylic effect on a window.
     *
     * @param hwnd Window handle
     * @param mode BlurMode::Solid (no effect) or BlurMode::Blur (acrylic)
     */
    void enableWindowBlur(HWND hwnd, BlurMode mode) noexcept;

    /**
     * Handle WM_NCHITTEST for window dragging via title bar area.
     *
     * Call this from your SubclassProc when handling WM_NCHITTEST.
     * Returns HTCAPTION if mouse is in drag zone, HTCLIENT otherwise.
     *
     * @param hwnd Window handle
     * @param lParam LPARAM from WM_NCHITTEST (contains mouse position)
     * @param titleHeight Height of the title bar drag zone (default 40px)
     * @param buttonsWidth Width of buttons area to exclude from drag zone (default 80px)
     * @return HTCAPTION for drag zone, HTCLIENT for content area
     */
    [[nodiscard]] LRESULT handleWindowDrag(
        HWND hwnd,
        LPARAM lParam,
        int titleHeight = TitleBarDefaults::HEIGHT,
        int buttonsWidth = TitleBarDefaults::BUTTONS_WIDTH) noexcept;

    /**
     * Force a Sciter popup/main window to appear on the taskbar with the app icon.
     * Removes WS_EX_TOOLWINDOW, adds WS_EX_APPWINDOW, ensures WS_MINIMIZEBOX and
     * WS_SYSMENU styles so clicking the taskbar button minimizes/restores the window,
     * applies SWP_FRAMECHANGED, and sets WM_SETICON from IDI_APP. Call AFTER all expand() calls.
     *
     * @param hwnd Window handle
     * @param iconId Resource ID for the window icon (e.g. IDI_APP)
     */
    void ForceTaskbarPresence(HWND hwnd, int iconId) noexcept;

    /**
     * Filter WM_STYLECHANGING to prevent Sciter from re-adding WS_EX_TOOLWINDOW
     * and ensure WS_MINIMIZEBOX / WS_SYSMENU are retained.
     * Call from SubclassProc. Modifies styleNew in-place; caller should fall through
     * to DefSubclassProc to propagate the corrected style.
     *
     * @param wParam wParam from WM_STYLECHANGING
     * @param lParam lParam from WM_STYLECHANGING (pointer to STYLESTRUCT)
     * @return true if the style was modified (caller should still fall through)
     */
    [[nodiscard]] bool GuardTaskbarStyle(WPARAM wParam, LPARAM lParam) noexcept;

    /**
     * Track minimize/restore from SubclassProc. Records SIZE_MINIMIZED in
     * wasMinimized and returns true (clearing the flag) on the first
     * WM_SIZE SIZE_RESTORED or WM_SHOWWINDOW(TRUE) after it — the point where
     * Sciter needs RepaintAfterRestore() to avoid a stale/blank frame (#258).
     */
    [[nodiscard]] bool ConsumeRestoreFromMinimized(UINT msg, WPARAM wParam,
                                                   bool& wasMinimized) noexcept;

    /// Theme accent defaults (COLORREF). Mirror --color-primary in theme.css.
    constexpr COLORREF DEFAULT_ACCENT_LIGHT = RGB(0x3B, 0x82, 0xF6);
    constexpr COLORREF DEFAULT_ACCENT_DARK  = RGB(0x60, 0xA5, 0xFA);

    [[nodiscard]] constexpr COLORREF EffectiveAccentColor(uint32_t accent, bool dark) noexcept {
        return accent != 0 ? static_cast<COLORREF>(accent)
                           : (dark ? DEFAULT_ACCENT_DARK : DEFAULT_ACCENT_LIGHT);
    }

    /**
     * Apply the user's UI colours to a loaded dialog (0 = theme default).
     *
     * Accent: overrides the single --color-primary variable on <body>;
     * theme.css derives every other accent shade from it. The default is
     * written explicitly too: Sciter cannot remove a variable override once
     * set, and the override outlives a light/dark switch, so call this again
     * whenever the body theme class changes.
     *
     * Title: sets --title-color and the body[custom-title] attribute that
     * theme.css keys the title rule on; removing the attribute restores the
     * theme's own text colour.
     */
    void ApplyUiColors(HWND hwnd, uint32_t accent, uint32_t title, bool dark);

    /// ApplyUiColors() with the colours stored in [ui].
    void ApplyUiColorsFromConfig(HWND hwnd, bool dark);

    /**
     * Log each change of the HWND's real WS_EX_TOPMOST bit next to the pin
     * state the dialog believes it has. Call on WM_WINDOWPOSCHANGED. #286:
     * something outside VKey drops the pin after Show Desktop on Win10, and
     * the log has to show whether the style, the dialog's own flag, or both
     * changed. lastTopmost is caller-owned state, initialised to -1.
     */
    void LogTopmostChange(HWND hwnd, const wchar_t* who, bool wantPinned,
                          int& lastTopmost) noexcept;

    /**
     * Force Sciter to re-layout and repaint the whole window after a restore.
     */
    void RepaintAfterRestore(HWND hwnd);

}  // namespace SciterHelper

}  // namespace NextKey
