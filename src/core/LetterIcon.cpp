// VKey - Icons made of the letters V, E and T
// SPDX-License-Identifier: GPL-3.0-only

#include "LetterIcon.h"

#include <algorithm>
#include <cstring>
#include <vector>

namespace NextKey {

bool IsTaskbarDark() noexcept {
    HIGHCONTRASTW contrast{};
    contrast.cbSize = sizeof(contrast);
    if (SystemParametersInfoW(SPI_GETHIGHCONTRAST, sizeof(contrast), &contrast, 0) &&
        (contrast.dwFlags & HCF_HIGHCONTRASTON) != 0) {
        // Such a theme has colors of its own and leaves the setting below as it was.
        const COLORREF ground = GetSysColor(COLOR_WINDOW);
        return 299 * GetRValue(ground) + 587 * GetGValue(ground) + 114 * GetBValue(ground) < 128 * 1000;
    }

    // RRF_RT_REG_DWORD rejects a tampered/corrupt value of another type.
    DWORD usesLight = 0;
    DWORD size = sizeof(usesLight);
    const bool isKnown = RegGetValueW(HKEY_CURRENT_USER,
        L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
        L"SystemUsesLightTheme", RRF_RT_REG_DWORD, nullptr, &usesLight, &size) == ERROR_SUCCESS;
    // Before Windows 10 1903 there is no such value, and the taskbar is always dark.
    return !isKnown || usesLight == 0;
}

HICON CreateLetterIcon(IconLetter letter, int size, LetterColors colors) noexcept try {
    const std::vector<uint32_t> pixels = PaintLetter(letter, size, colors);

    // The picture as an .ico file holds it: a header, the rows from the lowest to the highest,
    // and a mask that stays empty because the pixels have their own opacity.
    BITMAPINFOHEADER header{};
    header.biSize = sizeof(header);
    header.biWidth = size;
    header.biHeight = size * 2;  // the picture and the mask
    header.biPlanes = 1;
    header.biBitCount = 32;
    constexpr size_t HEADER_WORDS = sizeof(header) / sizeof(uint32_t);
    const size_t maskWords = static_cast<size_t>((size + 31) / 32) * size;
    std::vector<uint32_t> image(HEADER_WORDS + pixels.size() + maskWords);
    std::memcpy(image.data(), &header, sizeof(header));
    for (int y = 0; y < size; ++y) {
        const auto row = pixels.begin() + static_cast<ptrdiff_t>(size - 1 - y) * size;
        std::copy(row, row + size, image.begin() + HEADER_WORDS + static_cast<ptrdiff_t>(y) * size);
    }
    return CreateIconFromResourceEx(reinterpret_cast<BYTE*>(image.data()),
                                    static_cast<DWORD>(image.size() * sizeof(uint32_t)),
                                    TRUE, 0x00030000, size, size, LR_DEFAULTCOLOR);
} catch (...) {
    return nullptr;
}

}  // namespace NextKey
