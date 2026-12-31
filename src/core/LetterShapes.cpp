// VKey - The letters V, E and T as VKey draws them
// SPDX-License-Identifier: GPL-3.0-only

#include "LetterShapes.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>

namespace NextKey {
namespace {

struct Point {
    float x;
    float y;
};

/// Where the sides of a shape meet, clockwise.
using Corners = std::array<Point, 4>;

/// Shapes in one color, with straight sides and round corners.
struct LetterPart {
    std::vector<std::vector<Point>> shapes;  // the centers of the round corners
    float radius;
};

struct Letter {
    LetterPart body;
    LetterPart accent;
};

// The design has units of its own. An icon shows this square of it.
constexpr float VIEW_LEFT = 22.0f;
constexpr float VIEW_TOP = 22.9f;
constexpr float VIEW_SIZE = 222.0f;

constexpr float LETTER_TOP = 52.0f;
constexpr float LETTER_HEIGHT = 160.0f;
constexpr float CORNER_RADIUS = 12.0f;  // of E and T

float Length(float x, float y) noexcept {
    return std::sqrt(x * x + y * y);
}

/// The centers of the circles that touch both sides at each corner from the inside.
std::vector<Point> CornerCenters(const Corners& corners, float radius) {
    const auto inwards = [&](std::size_t from, std::size_t to) {
        const Point a = corners[from % 4];
        const Point b = corners[to % 4];
        const float length = Length(b.x - a.x, b.y - a.y);
        return Point{(a.y - b.y) / length, (b.x - a.x) / length};
    };
    std::vector<Point> centers;
    for (std::size_t corner = 0; corner < corners.size(); ++corner) {
        const Point a = inwards(corner + 3, corner);
        const Point b = inwards(corner, corner + 1);
        const float distance = radius / (1.0f + a.x * b.x + a.y * b.y);
        centers.push_back({corners[corner].x + (a.x + b.x) * distance,
                           corners[corner].y + (a.y + b.y) * distance});
    }
    return centers;
}

/// Distance from a point to the outline of a shape with straight sides, negative inside.
float DistanceToOutline(const std::vector<Point>& corners, Point point) noexcept {
    float nearest = std::numeric_limits<float>::infinity();
    bool isInside = false;
    for (std::size_t i = 0; i < corners.size(); ++i) {
        const Point a = corners[i];
        const Point b = corners[(i + 1) % corners.size()];
        const float width = b.x - a.x;
        const float height = b.y - a.y;
        const float along = std::clamp(
            ((point.x - a.x) * width + (point.y - a.y) * height) / (width * width + height * height),
            0.0f, 1.0f);
        nearest = std::min(nearest, Length(point.x - a.x - along * width,
                                           point.y - a.y - along * height));
        // A line to the right crosses the outline an odd number of times.
        if ((a.y > point.y) != (b.y > point.y) &&
            point.x < a.x + width * (point.y - a.y) / height) {
            isInside = !isInside;
        }
    }
    return isInside ? -nearest : nearest;
}

/// Puts the design on the pixels of an icon, straight edges where two pixels meet.
class PixelGrid {
public:
    explicit PixelGrid(int size) noexcept : unit_(static_cast<float>(size) / VIEW_SIZE) {}

    [[nodiscard]] Letter V() const {
        // Its only straight edge is the upper one, and the rest moves with it.
        const float down = Top() - (LETTER_TOP - VIEW_TOP) * unit_;
        const auto place = [&](std::vector<Point> centers, float radius) {
            for (Point& center : centers) {
                center = {(center.x - VIEW_LEFT) * unit_, (center.y - VIEW_TOP) * unit_ + down};
            }
            return LetterPart{{std::move(centers)}, Scaled(radius)};
        };
        return {place({{44.0f, 66.0f}, {77.0f, 66.0f}, {148.0f, 177.0f}, {127.0f, 198.0f},
                       {118.0f, 195.0f}}, 14.0f),
                place({{159.0f, 64.0f}, {224.0f, 64.0f}, {187.0f, 119.0f}}, 12.0f)};
    }

    /// A stem in the accent color that gets narrower downwards, and three bars along its edge.
    [[nodiscard]] Letter E() const {
        const float left = X(44.0f);
        const float right = X(220.0f);
        const float top = Top();
        const Bars bars = BarsOfE();
        const float second = top + bars.outer + bars.gap;
        const float third = second + bars.inner + bars.gap;
        const float bottom = third + bars.outer;
        const auto edge = [&](float y) {
            return left + Scaled(68.0f - 44.8f * (y - top) / (bottom - top));
        };
        const auto bar = [&](float upper, float thickness, float end) {
            const float lower = upper + thickness;
            const auto start = [&](float y) { return edge(y) + Scaled(24.0f); };
            return Corners{{{start(upper), upper}, {end, upper}, {end, lower}, {start(lower), lower}}};
        };
        return {Part({bar(top, bars.outer, right),
                      bar(second, bars.inner, right - std::round(Scaled(16.0f))),
                      bar(third, bars.outer, right)}),
                Part({Corners{{{left, top}, {edge(top), top}, {edge(bottom), bottom}, {left, bottom}}}})};
    }

    /// A bar in the accent color whose ends run inwards, and a stem that stands apart from it.
    [[nodiscard]] Letter T() const {
        const Bars bars = BarsOfE();
        const float top = Top();
        const float bottom = top + 2.0f * (bars.outer + bars.gap) + bars.inner;
        const float width = std::round(Scaled(60.0f));
        const float left = X(32.0f);
        const float stem = X(104.0f);
        // As much on the left of the stem as on its right.
        const float right = 2.0f * stem + width - left;
        const float lower = top + std::round(Scaled(46.0f));
        const float upper = lower + std::round(Scaled(26.0f));
        const auto slant = [&](float length) {
            const float scaled = Scaled(length);
            // Less than a pixel would only blur the edge.
            return scaled < 1.0f ? 0.0f : scaled;
        };
        const float inwards = slant(26.0f);
        const float narrower = slant(8.0f);
        return {Part({Corners{{{stem, upper}, {stem + width, upper},
                               {stem + width - narrower, bottom}, {stem + narrower, bottom}}}}),
                Part({Corners{{{left, top}, {right, top}, {right - inwards, lower},
                               {left + inwards, lower}}}})};
    }

private:
    /// How thick the bars of E are, and how far apart, so that E is as high as V.
    struct Bars {
        float outer;
        float inner;
        float gap;
    };

    [[nodiscard]] Bars BarsOfE() const noexcept {
        const float thickness = std::round(Scaled(40.0f));
        const float gap = std::round((Scaled(LETTER_HEIGHT) - 3.0f * thickness) / 2.0f);
        if (3.0f * gap > 2.0f * thickness) {
            // With 24 pixels E would look thinner than V: 4 and 3, where the design has 2 to 1.
            return {thickness + 1.0f, thickness, gap - 1.0f};
        }
        return {thickness, thickness, gap};
    }

    [[nodiscard]] float Scaled(float length) const noexcept { return length * unit_; }
    [[nodiscard]] float X(float x) const noexcept { return std::round((x - VIEW_LEFT) * unit_); }
    [[nodiscard]] float Top() const noexcept { return std::round((LETTER_TOP - VIEW_TOP) * unit_); }

    [[nodiscard]] LetterPart Part(const std::vector<Corners>& shapes) const {
        LetterPart part{{}, Scaled(CORNER_RADIUS)};
        for (const Corners& corners : shapes) {
            part.shapes.push_back(CornerCenters(corners, part.radius));
        }
        return part;
    }

    float unit_;  // pixels per unit of the design
};

float CoveredBy(const LetterPart& part, Point pixelCenter) noexcept {
    float distance = std::numeric_limits<float>::infinity();
    for (const auto& centers : part.shapes) {
        distance = std::min(distance, DistanceToOutline(centers, pixelCenter));
    }
    return std::clamp(0.5f - (distance - part.radius), 0.0f, 1.0f);
}

}  // namespace

std::vector<LetterCoverage> DrawLetter(IconLetter letter, int size) {
    const PixelGrid grid(size);
    const Letter parts = letter == IconLetter::V ? grid.V()
                       : letter == IconLetter::E ? grid.E()
                                                 : grid.T();
    std::vector<LetterCoverage> pixels;
    pixels.reserve(static_cast<std::size_t>(size) * static_cast<std::size_t>(size));
    for (int y = 0; y < size; ++y) {
        for (int x = 0; x < size; ++x) {
            const Point center{static_cast<float>(x) + 0.5f, static_cast<float>(y) + 0.5f};
            pixels.push_back({CoveredBy(parts.body, center), CoveredBy(parts.accent, center)});
        }
    }
    return pixels;
}

std::vector<uint32_t> PaintLetter(IconLetter letter, int size, LetterColors colors) {
    std::vector<uint32_t> pixels;
    for (const LetterCoverage& covered : DrawLetter(letter, size)) {
        const float below = covered.body * (1.0f - covered.accent);
        const float opacity = below + covered.accent;
        if (opacity == 0.0f) {
            pixels.push_back(0);
            continue;
        }
        const auto channel = [&](int shift) {
            const auto of = [&](uint32_t color) {
                return static_cast<float>((color >> shift) & 0xFFu);
            };
            const float mixed = (of(colors.body) * below + of(colors.accent) * covered.accent) / opacity;
            return static_cast<uint32_t>(std::lround(mixed));
        };
        // COLORREF has red in the lowest byte, a pixel has blue there.
        pixels.push_back(static_cast<uint32_t>(std::lround(opacity * 255.0f)) << 24 |
                         channel(0) << 16 | channel(8) << 8 | channel(16));
    }
    return pixels;
}

}  // namespace NextKey
