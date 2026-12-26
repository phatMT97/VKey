// VKey - Display-scale tests for the toast and the floating V/E icon
// SPDX-License-Identifier: GPL-3.0-only

#include "app/system/FloatingIcon.h"
#include "app/system/ToastPopup.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <cwchar>
#include <windows.h>

namespace NextKey {
namespace {

/// Pixel rows taken by the message when a toast is painted at this size.
int MessageHeight(int width, int height) {
    BITMAPINFO info{};
    info.bmiHeader.biSize = sizeof(info.bmiHeader);
    info.bmiHeader.biWidth = width;
    info.bmiHeader.biHeight = -height;
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;

    const HDC canvas = CreateCompatibleDC(nullptr);
    std::uint32_t* pixels = nullptr;
    const HBITMAP bitmap = CreateDIBSection(canvas, &info, DIB_RGB_COLORS,
                                            reinterpret_cast<void**>(&pixels), nullptr, 0);
    const HGDIOBJ previous = SelectObject(canvas, bitmap);
    ToastPopup::Paint(canvas, RECT{0, 0, width, height}, L"H", true);
    GdiFlush();

    // The message is in the lower half, right of the info icon.
    const auto pixel = [&](int x, int y) { return pixels[y * width + x] & 0xFFFFFFu; };
    const std::uint32_t background = pixel(width / 2, height * 3 / 4);
    int rows = 0;
    for (int y = height / 2; y < height * 15 / 16; ++y) {
        for (int x = width / 7; x < width / 2; ++x) {
            if (pixel(x, y) != background) {
                ++rows;
                break;
            }
        }
    }

    SelectObject(canvas, previous);
    DeleteObject(bitmap);
    DeleteDC(canvas);
    return rows;
}

TEST(ToastPopupScaleTest, MessageGrowsWithTheToast) {
    const int normal = MessageHeight(280, 64);
    ASSERT_GT(normal, 5);
    EXPECT_NEAR(MessageHeight(560, 128), 2 * normal, 2);
}

class FloatingIconScaleTest : public ::testing::Test {
protected:
    void SetUp() override {
        ASSERT_TRUE(icon_.Create(GetModuleHandleW(nullptr)));  // stays hidden
        // This thread only: the VKey running on this PC may own such a window too.
        EnumThreadWindows(GetCurrentThreadId(), [](HWND hwnd, LPARAM found) -> BOOL {
            wchar_t name[32]{};
            GetClassNameW(hwnd, name, 32);
            if (std::wcscmp(name, L"VKeyFloatingIcon") != 0) return TRUE;
            *reinterpret_cast<HWND*>(found) = hwnd;
            return FALSE;
        }, reinterpret_cast<LPARAM>(&hwnd_));
        ASSERT_NE(hwnd_, nullptr);
    }

    void ChangeScale(int dpi, const RECT& suggested) {
        SendMessageW(hwnd_, WM_DPICHANGED, MAKEWPARAM(dpi, dpi), reinterpret_cast<LPARAM>(&suggested));
    }

    [[nodiscard]] RECT WindowRect() const {
        RECT rect{};
        GetWindowRect(hwnd_, &rect);
        return rect;
    }

    FloatingIcon icon_;
    HWND hwnd_ = nullptr;
};

TEST_F(FloatingIconScaleTest, DragToAnotherScaleResizesUnderTheCursor) {
    const RECT suggested{100, 120, 136, 156};
    SendMessageW(hwnd_, WM_ENTERSIZEMOVE, 0, 0);
    ChangeScale(144, suggested);
    SendMessageW(hwnd_, WM_EXITSIZEMOVE, 0, 0);

    const RECT actual = WindowRect();
    EXPECT_EQ(actual.right - actual.left, 36);
    EXPECT_EQ(actual.bottom - actual.top, 36);
    EXPECT_EQ(icon_.GetPosX(), 100);
    EXPECT_EQ(icon_.GetPosY(), 120);
}

// A full-screen game can change the scale and back. The spot Windows suggests
// for that must not replace the one the user chose (#233).
TEST_F(FloatingIconScaleTest, ScaleChangeKeepsTheChosenPosition) {
    icon_.SetPosition(300, 200);
    ChangeScale(144, RECT{500, 400, 536, 436});

    const RECT actual = WindowRect();
    EXPECT_EQ(actual.left, 300);
    EXPECT_EQ(actual.top, 200);
    EXPECT_EQ(icon_.GetPosX(), 300);
    EXPECT_EQ(icon_.GetPosY(), 200);
}

}  // namespace
}  // namespace NextKey
