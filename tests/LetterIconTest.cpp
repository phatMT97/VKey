// VKey - Tests for icons made of the letters
// SPDX-License-Identifier: GPL-3.0-only

#include "core/LetterIcon.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <vector>
#include <windows.h>

namespace NextKey {
namespace {

/// What Windows shows when it draws the icon on a ground in one color.
std::vector<uint32_t> DrawOn(HICON icon, int size, uint32_t ground) {
    BITMAPINFO info{};
    info.bmiHeader.biSize = sizeof(info.bmiHeader);
    info.bmiHeader.biWidth = size;
    info.bmiHeader.biHeight = -size;
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    const HDC canvas = CreateCompatibleDC(nullptr);
    uint32_t* bits = nullptr;
    const HBITMAP bitmap = CreateDIBSection(canvas, &info, DIB_RGB_COLORS,
                                            reinterpret_cast<void**>(&bits), nullptr, 0);
    const HGDIOBJ previous = SelectObject(canvas, bitmap);
    std::vector<uint32_t> pixels(static_cast<size_t>(size) * size, ground);
    std::copy(pixels.begin(), pixels.end(), bits);
    EXPECT_TRUE(DrawIconEx(canvas, 0, 0, icon, size, size, 0, nullptr, DI_NORMAL));
    GdiFlush();
    for (size_t i = 0; i < pixels.size(); ++i) pixels[i] = bits[i] & 0xFFFFFFu;
    SelectObject(canvas, previous);
    DeleteObject(bitmap);
    DeleteDC(canvas);
    return pixels;
}

TEST(LetterIconTest, WindowsDrawsTheLetterAndLeavesTheGround) {
    const LetterColors colors{0x00FFFFFF, 0x00637AFF};  // white, #FF7A63
    for (const int size : {16, 20, 24, 28, 32, 40, 48, 64}) {
        for (const IconLetter letter : {IconLetter::V, IconLetter::E, IconLetter::T}) {
            const HICON icon = CreateLetterIcon(letter, size, colors);
            ASSERT_NE(icon, nullptr) << size;
            ICONINFO info{};
            ASSERT_TRUE(GetIconInfo(icon, &info));
            BITMAP bitmap{};
            GetObjectW(info.hbmColor, sizeof(bitmap), &bitmap);
            EXPECT_EQ(bitmap.bmWidth, size);
            EXPECT_EQ(bitmap.bmHeight, size);
            DeleteObject(info.hbmColor);
            DeleteObject(info.hbmMask);

            const std::vector<LetterCoverage> covered = DrawLetter(letter, size);
            const std::vector<uint32_t> shown = DrawOn(icon, size, 0x203040);
            for (size_t i = 0; i < covered.size(); ++i) {
                if (covered[i].body == 1.0f) {
                    ASSERT_EQ(shown[i], 0xFFFFFFu) << size << ", pixel " << i;
                } else if (covered[i].accent == 1.0f) {
                    ASSERT_EQ(shown[i], 0xFF7A63u) << size << ", pixel " << i;
                } else if (covered[i].body + covered[i].accent == 0.0f) {
                    ASSERT_EQ(shown[i], 0x203040u) << size << ", pixel " << i;
                }
            }
            EXPECT_TRUE(DestroyIcon(icon));
        }
    }
}

}  // namespace
}  // namespace NextKey
