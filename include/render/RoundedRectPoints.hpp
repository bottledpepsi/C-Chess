#pragma once

// The outline of a rounded rectangle as a list of points, for sf::Shape.
// Header-only and free of any window or graphics context, so it can be tested.

#include <SFML/System/Vector2.hpp>

#include <algorithm>
#include <cmath>
#include <numbers>
#include <vector>

namespace draw {
    // Points run clockwise from the top-right corner. A radius of half the
    // width or height (a pill or a circle) makes neighbouring corners meet
    // at the same point; that point is listed once. A repeated point leaves
    // a zero-length edge, and the shape's outline turns that into a spike.
    inline std::vector<sf::Vector2f> roundedRectPoints(const sf::Vector2f size, float radius,
                                                       const std::size_t pointsPerCorner = 12) {
        radius = std::max(0.f, std::min({radius, size.x / 2.f, size.y / 2.f}));

        if (radius <= 0.f) {
            return {{0.f, 0.f}, {size.x, 0.f}, {size.x, size.y}, {0.f, size.y}};
        }

        const sf::Vector2f centres[4] = {
            {size.x - radius, radius},
            {size.x - radius, size.y - radius},
            {radius, size.y - radius},
            {radius, radius}
        };

        std::vector<sf::Vector2f> points;
        points.reserve(4 * pointsPerCorner);
        for (std::size_t corner = 0; corner < 4; ++corner) {
            for (std::size_t step = 0; step < pointsPerCorner; ++step) {
                const float degrees = static_cast<float>(corner) * 90.f - 90.f +
                                      90.f * static_cast<float>(step) /
                                      static_cast<float>(pointsPerCorner - 1);
                const float radians = degrees * std::numbers::pi_v<float> / 180.f;
                points.push_back({centres[corner].x + radius * std::cos(radians),
                                  centres[corner].y + radius * std::sin(radians)});
            }
        }

        auto same = [](const sf::Vector2f a, const sf::Vector2f b) {
            return std::abs(a.x - b.x) < 0.01f && std::abs(a.y - b.y) < 0.01f;
        };

        std::vector<sf::Vector2f> unique;
        unique.reserve(points.size());
        for (const sf::Vector2f p: points) {
            if (unique.empty() || !same(unique.back(), p)) {
                unique.push_back(p);
            }
        }
        while (unique.size() > 1 && same(unique.front(), unique.back())) {
            unique.pop_back();
        }
        return unique;
    }
}
