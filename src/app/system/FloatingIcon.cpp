// VKey - Floating V/E Icon Overlay Implementation
// SPDX-License-Identifier: GPL-3.0-only
//
// Pure GDI + direct pixel math — no GDI+ dependency.
// Draggable via WM_NCHITTEST → HTCAPTION.

#include "FloatingIcon.h"
#include "ScaleHelper.h"
#include "core/Debug.h"
#include "core/CrashLog.h"

#include <cmath>
#include <exception>
#include <windowsx.h>  // GET_X_LPARAM, GET_Y_LPARAM

namespace NextKey {

static FloatingIcon* g_floatingInstance = nullptr;

// Colors (RGB components)
static constexpr uint8_t V_R = 0xE5, V_G = 0x39, V_B = 0x35;  // Red
static constexpr uint8_t E_R = 0x1E, E_G = 0x88, E_B = 0xE5;  // Blue

static inline uint8_t Clamp255(float v) noexcept {
    return static_cast<uint8_t>(v < 0.0f ? 0.0f : (v > 255.0f ? 255.0f : v));
}

/// Render a single icon bitmap (V or E) into a 32-bit premultiplied-ARGB DIB.
static HBITMAP RenderIconBitmap(uint8_t bgR, uint8_t bgG, uint8_t bgB,
                                const wchar_t* letter, int S) {
    HDC hdcScreen = GetDC(nullptr);
    HDC hdcMem = CreateCompatibleDC(hdcScreen);

    BITMAPINFO bmi = {};
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = S;
    bmi.bmiHeader.biHeight = -S;
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;

    uint32_t* px = nullptr;
    HBITMAP hBmp = CreateDIBSection(hdcMem, &bmi, DIB_RGB_COLORS,
                                    reinterpret_cast<void**>(&px), nullptr, 0);
    if (!hBmp) {
        DeleteDC(hdcMem);
        ReleaseDC(nullptr, hdcScreen);
        return nullptr;
    }

    // ── Anti-aliased circle via distance field ──────────────────
    const float cx = S * 0.5f;
    const float cy = S * 0.5f;
    const float outerR = S * 0.5f - 0.5f;
    const float innerR = outerR - static_cast<float>(S) / FloatingIcon::ICON_SIZE;

    for (int y = 0; y < S; y++) {
        for (int x = 0; x < S; x++) {
            float dx = x + 0.5f - cx;
            float dy = y + 0.5f - cy;
            float d = std::sqrt(dx * dx + dy * dy);

            float main = 0.0f;
            if (d <= innerR - 0.5f)
                main = 1.0f;
            else if (d < innerR + 0.5f)
                main = innerR + 0.5f - d;

            float shadow = 0.0f;
            if (d > innerR - 0.5f && d <= outerR + 0.5f) {
                float ring = 1.0f;
                if (d > outerR - 0.5f)
                    ring = outerR + 0.5f - d;
                shadow = ring * 0.4f * (1.0f - main);
            }

            float a = main + shadow * (1.0f - main);
            px[y * S + x] = (Clamp255(a * 255.0f) << 24) |
                             (Clamp255(bgR * main) << 16) |
                             (Clamp255(bgG * main) << 8) |
                              Clamp255(bgB * main);
        }
    }

    // ── Letter via GDI DrawText (white on black → R = coverage) ─
    uint32_t* textPx = nullptr;
    HBITMAP hText = CreateDIBSection(hdcMem, &bmi, DIB_RGB_COLORS,
                                     reinterpret_cast<void**>(&textPx), nullptr, 0);
    if (hText) {
        HDC hdcText = CreateCompatibleDC(hdcScreen);
        HGDIOBJ oldText = SelectObject(hdcText, hText);

        RECT rc = {0, 0, S, S};
        FillRect(hdcText, &rc, static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)));

        // Use "Segoe UI" — available on Win7+. "Segoe UI Variable Text" is Win11-only
        // and CreateFontW silently substitutes (never returns NULL), so fallback was dead code.
        HFONT hFont = CreateFontW(
            S / 2, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            ANTIALIASED_QUALITY, DEFAULT_PITCH, L"Segoe UI");

        HGDIOBJ oldFont = SelectObject(hdcText, hFont);
        SetTextColor(hdcText, RGB(255, 255, 255));
        SetBkMode(hdcText, TRANSPARENT);
        DrawTextW(hdcText, letter, 1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        GdiFlush();

        for (int i = 0; i < S * S; i++) {
            uint8_t textAlpha = (textPx[i] >> 16) & 0xFF;
            if (textAlpha == 0) continue;

            float ta = textAlpha / 255.0f;
            uint8_t ba = (px[i] >> 24);
            uint8_t br = (px[i] >> 16) & 0xFF;
            uint8_t bg = (px[i] >> 8) & 0xFF;
            uint8_t bb =  px[i] & 0xFF;

            float ita = 1.0f - ta;
            float outA = ta + (ba / 255.0f) * ita;
            px[i] = (Clamp255(outA * 255.0f) << 24) |
                     (Clamp255(255.0f * ta + br * ita) << 16) |
                     (Clamp255(255.0f * ta + bg * ita) << 8) |
                      Clamp255(255.0f * ta + bb * ita);
        }

        SelectObject(hdcText, oldFont);
        DeleteObject(hFont);
        SelectObject(hdcText, oldText);
        DeleteDC(hdcText);
        DeleteObject(hText);
    }

    DeleteDC(hdcMem);
    ReleaseDC(nullptr, hdcScreen);
    return hBmp;
}

FloatingIcon::~FloatingIcon() {
    Destroy();
}

bool FloatingIcon::Create(HINSTANCE hInstance, bool initialVietnamese) {
    vietnameseMode_ = initialVietnamese;
    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof(WNDCLASSEXW);
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = L"VKeyFloatingIcon";

    if (!RegisterClassExW(&wc)) {
        if (GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
            return false;
    }

    // No WS_EX_TRANSPARENT — window accepts mouse input for drag
    hwnd_ = CreateWindowExW(
        WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_LAYERED | WS_EX_NOACTIVATE,
        L"VKeyFloatingIcon",
        L"",
        WS_POPUP,
        0, 0, ICON_SIZE, ICON_SIZE,
        nullptr, nullptr, hInstance, nullptr);

    if (!hwnd_)
        return false;

    g_floatingInstance = this;
    Place();

    NEXTKEY_LOG(L"FloatingIcon created at (%d,%d), %d px", posX_, posY_, size_);
    return true;
}

void FloatingIcon::Destroy() noexcept {
    if (hwnd_) {
        DestroyWindow(hwnd_);
        hwnd_ = nullptr;
    }
    if (bmpV_) { DeleteObject(bmpV_); bmpV_ = nullptr; }
    if (bmpE_) { DeleteObject(bmpE_); bmpE_ = nullptr; }
    visible_ = false;
    isDragging_ = false;
    if (g_floatingInstance == this) {
        g_floatingInstance = nullptr;
    }
}

void FloatingIcon::Place() noexcept {
    const bool useDefault = posX_ == INT32_MIN || posY_ == INT32_MIN;
    // Twice: the monitor the icon lands on decides its size, and the default
    // corner and the clamp both depend on that size.
    for (int pass = 0; pass < 2; ++pass) {
        if (useDefault) ComputeDefaultPosition();
        int x = posX_, y = posY_;
        ClampToWorkArea(x, y, size_);
        SetWindowPos(hwnd_, HWND_TOPMOST, x, y, size_, size_, SWP_NOACTIVATE);
        SetSize(ScaleHelper::scaleForWindow(hwnd_, ICON_SIZE));
    }
    ApplyBitmap();
}

void FloatingIcon::SetSize(int size) noexcept {
    if (size == size_ && bmpV_) return;
    size_ = size;
    if (bmpV_) DeleteObject(bmpV_);
    if (bmpE_) DeleteObject(bmpE_);
    bmpV_ = RenderIconBitmap(V_R, V_G, V_B, L"V", size_);
    bmpE_ = RenderIconBitmap(E_R, E_G, E_B, L"E", size_);
}

void FloatingIcon::SetVietnameseMode(bool enabled) noexcept {
    if (vietnameseMode_ == enabled) return;
    vietnameseMode_ = enabled;
    if (visible_ && hwnd_) {
        ApplyBitmap();
    }
}

void FloatingIcon::SetVisible(bool visible) noexcept {
    if (visible_ == visible) return;
    visible_ = visible;
    if (hwnd_) {
        ShowWindow(hwnd_, visible ? SW_SHOWNOACTIVATE : SW_HIDE);
        // Windows does not promise to report scale changes to a hidden window.
        if (visible) Place();
    }
}

void FloatingIcon::SetPosition(int x, int y) noexcept {
    posX_ = x;
    posY_ = y;
    if (hwnd_) Place();
}

void FloatingIcon::ComputeDefaultPosition() noexcept {
    // Default corner is relative to whichever monitor the user is currently
    // on (matches ToastPopup's convention), not always the primary monitor.
    POINT cursor;
    GetCursorPos(&cursor);
    HMONITOR mon = MonitorFromPoint(cursor, MONITOR_DEFAULTTONEAREST);
    MONITORINFO mi = { sizeof(mi) };
    GetMonitorInfoW(mon, &mi);
    const int inset = size_ + MulDiv(MARGIN, size_, ICON_SIZE);
    posX_ = mi.rcWork.right - inset;
    posY_ = mi.rcWork.bottom - inset;
}

void FloatingIcon::ClampToWorkArea(int& x, int& y, int size) noexcept {
    POINT pt = { x, y };
    HMONITOR mon = MonitorFromPoint(pt, MONITOR_DEFAULTTONEAREST);
    MONITORINFO mi = { sizeof(mi) };
    GetMonitorInfoW(mon, &mi);
    const int maxX = mi.rcWork.right - size;
    const int maxY = mi.rcWork.bottom - size;
    if (x < mi.rcWork.left) x = mi.rcWork.left;
    if (y < mi.rcWork.top) y = mi.rcWork.top;
    if (x > maxX) x = maxX;
    if (y > maxY) y = maxY;
}

void FloatingIcon::ApplyBitmap() noexcept {
    if (!hwnd_) return;

    HBITMAP bmp = vietnameseMode_ ? bmpV_ : bmpE_;
    if (!bmp) return;

    HDC hdcScreen = GetDC(nullptr);
    HDC hdcMem = CreateCompatibleDC(hdcScreen);
    HGDIOBJ oldBmp = SelectObject(hdcMem, bmp);

    RECT rc;
    GetWindowRect(hwnd_, &rc);
    POINT ptPos = { rc.left, rc.top };
    SIZE sizeWnd = { size_, size_ };
    POINT ptSrc = { 0, 0 };
    BLENDFUNCTION blend = {};
    blend.BlendOp = AC_SRC_OVER;
    blend.SourceConstantAlpha = 220;
    blend.AlphaFormat = AC_SRC_ALPHA;

    UpdateLayeredWindow(hwnd_, hdcScreen, &ptPos, &sizeWnd, hdcMem, &ptSrc, 0, &blend, ULW_ALPHA);

    SelectObject(hdcMem, oldBmp);
    DeleteDC(hdcMem);
    ReleaseDC(nullptr, hdcScreen);
}

LRESULT CALLBACK FloatingIcon::WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) try {
    switch (msg) {
    case WM_NCHITTEST: {
        // Hit-test: only the circle area is draggable, rest is click-through
        RECT rc;
        GetWindowRect(hwnd, &rc);
        float r = (rc.right - rc.left) * 0.5f;
        float dx = GET_X_LPARAM(lParam) + 0.5f - rc.left - r;
        float dy = GET_Y_LPARAM(lParam) + 0.5f - rc.top - r;
        if (dx * dx + dy * dy <= r * r)
            return HTCAPTION;       // Draggable
        return HTTRANSPARENT;       // Click-through outside circle
    }

    case WM_NCLBUTTONDBLCLK:
        return 0;  // Ignore double-click (don't maximize)

    case WM_ENTERSIZEMOVE:
        if (g_floatingInstance) g_floatingInstance->isDragging_ = true;
        return 0;

    case WM_EXITSIZEMOVE:
        // User finished dragging — update in-memory position.
        // Persisted to TOML at app exit only (no file I/O on drag).
        if (g_floatingInstance) {
            g_floatingInstance->isDragging_ = false;
            RECT rc;
            GetWindowRect(hwnd, &rc);
            g_floatingInstance->posX_ = rc.left;
            g_floatingInstance->posY_ = rc.top;
            g_floatingInstance->ApplyBitmap();
        }
        return 0;

    case WM_DPICHANGED:
        if (g_floatingInstance && g_floatingInstance->isDragging_) {
            // The suggested corner keeps the icon under the cursor.
            const auto* suggested = reinterpret_cast<const RECT*>(lParam);
            const int size = MulDiv(ICON_SIZE, LOWORD(wParam), ScaleHelper::DEFAULT_DPI);
            g_floatingInstance->SetSize(size);
            SetWindowPos(hwnd, nullptr, suggested->left, suggested->top, size, size,
                         SWP_NOZORDER | SWP_NOACTIVATE);
            g_floatingInstance->ApplyBitmap();
        } else if (g_floatingInstance && g_floatingInstance->hwnd_) {
            g_floatingInstance->Place();
        }
        return 0;

    case WM_SETTINGCHANGE:
        // Taskbar autohide/reveal and similar work-area-only changes come
        // through here (not WM_DISPLAYCHANGE) with wParam == SPI_SETWORKAREA.
        if (wParam != SPI_SETWORKAREA)
            return DefWindowProcW(hwnd, msg, wParam, lParam);
        [[fallthrough]];
    case WM_DISPLAYCHANGE:
        if (g_floatingInstance && g_floatingInstance->hwnd_) {
            // Reclamp a copy of the preferred position — posX_/posY_ itself
            // is left untouched so a shrink (e.g. a game switching resolution)
            // followed by a restore snaps back to the original spot instead
            // of staying wherever the shrink clamped it to.
            g_floatingInstance->Place();
        }
        return 0;
    }

    return DefWindowProcW(hwnd, msg, wParam, lParam);
} catch (const std::exception& e) {
    CrashLog(L"FloatingIcon::WndProc", e.what());
    return DefWindowProcW(hwnd, msg, wParam, lParam);
} catch (...) {
    CrashLog(L"FloatingIcon::WndProc", "(non-std exception)");
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

}  // namespace NextKey
