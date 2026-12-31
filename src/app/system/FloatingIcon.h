// VKey - Floating V/E Icon Overlay
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <Windows.h>
#include <climits>
#include <cstdint>

namespace NextKey {

/// Lightweight floating overlay showing V/E input mode.
/// Direct pixel math — no Sciter, no GDI+.
/// Draggable via HTCAPTION, per-pixel alpha via UpdateLayeredWindow.
class FloatingIcon {
public:
    FloatingIcon() = default;
    ~FloatingIcon();

    FloatingIcon(const FloatingIcon&) = delete;
    FloatingIcon& operator=(const FloatingIcon&) = delete;

    /// Create the overlay window (hidden by default)
    [[nodiscard]] bool Create(HINSTANCE hInstance, bool initialVietnamese = true);

    /// Destroy the overlay window and free resources
    void Destroy() noexcept;

    /// Update displayed mode (no-op if unchanged)
    void SetVietnameseMode(bool enabled) noexcept;

    /// Show or hide the overlay
    void SetVisible(bool visible) noexcept;

    /// Restore saved position (INT32_MIN = use default bottom-right)
    void SetPosition(int x, int y) noexcept;

    [[nodiscard]] bool IsCreated() const noexcept { return hwnd_ != nullptr; }
    [[nodiscard]] bool IsVisible() const noexcept { return visible_; }
    [[nodiscard]] int GetPosX() const noexcept { return posX_; }
    [[nodiscard]] int GetPosY() const noexcept { return posY_; }

    /// Edge length at 100 % display scale
    static constexpr int ICON_SIZE = 24;

private:
    /// Move to the preferred position, sized for the scale of the monitor there
    void Place() noexcept;
    /// Draw both letters for this edge length in pixels and the theme of Windows (no-op if unchanged)
    void SetSize(int size) noexcept;
    void ApplyBitmap() noexcept;
    void ComputeDefaultPosition() noexcept;
    /// Clamp (x,y) into the work area of the monitor nearest that point.
    /// Static/stateless so it never overwrites the caller's preferred position —
    /// only the copy passed in is adjusted (issue #223: clamping used to
    /// destructively overwrite posX_/posY_ against the *primary* monitor only,
    /// so it was both non-restorable and wrong on multi-monitor setups).
    static void ClampToWorkArea(int& x, int& y, int size) noexcept;
    static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);

    HWND hwnd_ = nullptr;
    bool vietnameseMode_ = true;
    bool visible_ = false;
    bool isDragging_ = false;
    int size_ = ICON_SIZE;  // edge length in pixels on the current monitor
    bool dark_ = false;     // the bitmaps are drawn for the dark theme
    int posX_ = INT32_MIN;
    int posY_ = INT32_MIN;

    HBITMAP bmpV_ = nullptr;
    HBITMAP bmpE_ = nullptr;

    static constexpr int MARGIN = 20;
};

}  // namespace NextKey
