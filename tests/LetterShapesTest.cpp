// VKey - Tests for the letters of the icons
// SPDX-License-Identifier: GPL-3.0-only

#include "core/LetterShapes.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <vector>

namespace NextKey {
namespace {

constexpr IconLetter ALL_LETTERS[] = {IconLetter::V, IconLetter::E, IconLetter::T};

/// From the taskbar at 100 % to a large letter at 300 %.
constexpr int SMALLEST = 16;
constexpr int LARGEST = 108;

/// The first and the last row that a letter covers for the most part.
struct Rows {
    int first;
    int last;
};

Rows RowsOf(IconLetter letter, int size) {
    const std::vector<LetterCoverage> pixels = DrawLetter(letter, size);
    Rows rows{size, -1};
    for (int y = 0; y < size; ++y) {
        const auto row = pixels.begin() + static_cast<std::ptrdiff_t>(y) * size;
        if (std::any_of(row, row + size, [](const LetterCoverage& c) { return c.body + c.accent > 0.5f; })) {
            rows.first = std::min(rows.first, y);
            rows.last = y;
        }
    }
    return rows;
}

TEST(LetterShapesTest, AllLettersAreAsHighAsV) {
    for (int size = SMALLEST; size <= LARGEST; ++size) {
        const Rows v = RowsOf(IconLetter::V, size);
        for (const IconLetter letter : {IconLetter::E, IconLetter::T}) {
            const Rows rows = RowsOf(letter, size);
            EXPECT_EQ(rows.first, v.first) << size;
            EXPECT_NEAR(rows.last, v.last, 1) << size;
        }
    }
}

TEST(LetterShapesTest, TheTwoPartsStandApart) {
    for (int size = SMALLEST; size <= LARGEST; ++size) {
        for (const IconLetter letter : ALL_LETTERS) {
            for (const LetterCoverage& covered : DrawLetter(letter, size)) {
                ASSERT_FALSE(covered.body >= 0.5f && covered.accent >= 0.5f) << size;
            }
        }
        // Between the stem of E and each of its bars some pixel shows the ground.
        const std::vector<LetterCoverage> e = DrawLetter(IconLetter::E, size);
        for (int y = 0; y < size; ++y) {
            int stem = -1;
            int bar = size;
            for (int x = size - 1; x >= 0; --x) {
                const LetterCoverage& covered = e[y * size + x];
                if (covered.body > 0.5f) bar = x;
                if (stem < 0 && covered.accent > 0.5f) stem = x;
            }
            if (stem < 0 || bar == size) continue;
            float least = 1.0f;
            for (int x = stem + 1; x < bar; ++x) {
                least = std::min(least, e[y * size + x].body + e[y * size + x].accent);
            }
            EXPECT_LT(least, 0.4f) << size << ", row " << y;
        }
    }
}

TEST(LetterShapesTest, StraightEdgesAreSharp) {
    const auto isWhole = [](float part) { return part <= 0.01f || part >= 0.99f; };
    for (int size = SMALLEST; size <= LARGEST; ++size) {
        const std::vector<LetterCoverage> e = DrawLetter(IconLetter::E, size);
        const std::vector<LetterCoverage> t = DrawLetter(IconLetter::T, size);
        const int bars = size * 68 / 100;
        for (int y = 0; y < size; ++y) {
            EXPECT_TRUE(isWhole(e[y * size + bars].body)) << "E " << size << ", row " << y;
            EXPECT_TRUE(isWhole(t[y * size + size / 2].body)) << "T " << size << ", row " << y;
            EXPECT_TRUE(isWhole(t[y * size + size / 2].accent)) << "T " << size << ", row " << y;
        }
    }
}

TEST(LetterShapesTest, PaintTakesColorrefAndGivesArgb) {
    constexpr int SIZE = 32;
    const LetterColors colors{0x00112233, 0x00445566};  // red 33 and 66, blue 11 and 44
    const std::vector<LetterCoverage> covered = DrawLetter(IconLetter::T, SIZE);
    const std::vector<uint32_t> pixels = PaintLetter(IconLetter::T, SIZE, colors);
    ASSERT_EQ(pixels.size(), covered.size());
    int body = 0;
    int accent = 0;
    int empty = 0;
    for (std::size_t i = 0; i < pixels.size(); ++i) {
        if (covered[i].body == 1.0f) {
            EXPECT_EQ(pixels[i], 0xFF332211u);
            ++body;
        } else if (covered[i].accent == 1.0f) {
            EXPECT_EQ(pixels[i], 0xFF665544u);
            ++accent;
        } else if (covered[i].body + covered[i].accent == 0.0f) {
            EXPECT_EQ(pixels[i], 0u);
            ++empty;
        }
    }
    EXPECT_GT(body, 40);
    EXPECT_GT(accent, 40);
    EXPECT_GT(empty, 400);
}

}  // namespace
}  // namespace NextKey
