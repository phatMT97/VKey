// VKey - Floating V/E Icon Overlay Implementation
// SPDX-License-Identifier: GPL-3.0-only
//
// Direct pixel math — no GDI+ dependency.
// Draggable via WM_NCHITTEST → HTCAPTION.

#include "FloatingIcon.h"
#include "DarkModeHelper.h"
#include "ScaleHelper.h"
#include "core/Debug.h"
#include "core/CrashLog.h"
#include "core/TrayLetterDecision.h"

#include <algorithm>
#include <cmath>
#include <cwchar>
#include <exception>
#include <vector>
#include <windowsx.h>  // GET_X_LPARAM, GET_Y_LPARAM

namespace NextKey {

static FloatingIcon* g_floatingInstance = nullptr;

/// The disc under the letter, 0xRRGGBB.
struct DiscColors {
    uint32_t ground;
    uint32_t rim;
};
static constexpr DiscColors DARK_DISC{0x1F222B, 0x41434B};
static constexpr DiscColors LIGHT_DISC{0xE9EBEF, 0xFAFAFB};

/// How much of a pixel lies inside an outline that is `distance` away from its center.
static float CoveredBy(float distance) noexcept {
    return std::clamp(0.5f - distance, 0.0f, 1.0f);
}

static float Channel(uint32_t color, int shift) noexcept {
    return static_cast<float>((color >> shift) & 0xFFu);
}

/// Draw a letter on its disc into a 32-bit premultiplied-ARGB DIB.
static HBITMAP RenderIconBitmap(IconLetter letter, int size, bool dark) noexcept try {
    int letterSize = size * 2 / 3;
    letterSize += (size - letterSize) % 2;  // as much on its left as on its right
    const int inset = (size - letterSize) / 2;
    const std::vector<uint32_t> ink = PaintLetter(letter, letterSize, LogoLetterColors(dark));

    BITMAPINFO bmi = {};
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = size;
    bmi.bmiHeader.biHeight = -size;
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;
    uint32_t* pixels = nullptr;
    const HBITMAP bitmap = CreateDIBSection(nullptr, &bmi, DIB_RGB_COLORS,
                                            reinterpret_cast<void**>(&pixels), nullptr, 0);
    if (!bitmap) return nullptr;

    const DiscColors disc = dark ? DARK_DISC : LIGHT_DISC;
    const float radius = size * 0.5f;
    const float rimWidth = static_cast<float>(size) / FloatingIcon::ICON_SIZE;
    for (int y = 0; y < size; ++y) {
        for (int x = 0; x < size; ++x) {
            const float distance = std::hypot(x + 0.5f - radius, y + 0.5f - radius);
            const float opacity = CoveredBy(distance - radius);
            const float inside = CoveredBy(distance - radius + rimWidth);
            const int column = x - inset;
            const int row = y - inset;
            const bool isOnLetter = column >= 0 && column < letterSize && row >= 0 && row < letterSize;
            const uint32_t letterPixel = isOnLetter ? ink[row * letterSize + column] : 0;
            const float covered = Channel(letterPixel, 24) / 255.0f;

            uint32_t pixel = static_cast<uint32_t>(std::lround(opacity * 255.0f)) << 24;
            for (const int shift : {0, 8, 16}) {
                const float under = std::lerp(Channel(disc.rim, shift), Channel(disc.ground, shift), inside);
                const float color = std::lerp(under, Channel(letterPixel, shift), covered);
                pixel |= static_cast<uint32_t>(std::lround(color * opacity)) << shift;
            }
            pixels[y * size + x] = pixel;
        }
    }
    return bitmap;
} catch (...) {
    return nullptr;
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
    const bool dark = DarkModeHelper::IsWindowsDarkMode();
    if (size == size_ && dark == dark_ && bmpV_) return;
    size_ = size;
    dark_ = dark;
    if (bmpV_) DeleteObject(bmpV_);
    if (bmpE_) DeleteObject(bmpE_);
    bmpV_ = RenderIconBitmap(IconLetter::V, size_, dark_);
    bmpE_ = RenderIconBitmap(IconLetter::E, size_, dark_);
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
        // The other theme of Windows needs the other disc.
        if (wParam != SPI_SETWORKAREA &&
            !(lParam && std::wcscmp(reinterpret_cast<LPCWSTR>(lParam), L"ImmersiveColorSet") == 0))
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
