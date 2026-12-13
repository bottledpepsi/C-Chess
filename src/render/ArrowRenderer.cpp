#include "../../include/render/ArrowRenderer.hpp"

#include <cmath>

#include "../../include/render/BoardConstants.hpp"
#include "../../include/render/Theme.hpp"

namespace {
    // The Python game's arrow, in pixels at its 75 px squares.
    constexpr float WIDTH = 10.f;
    constexpr float HEAD = 18.f;
    constexpr float WING = 0.55f;   // half the head's width, as a fraction of its length

    void polygon(sf::RenderTarget &target, std::initializer_list<sf::Vector2f> points,
                 const sf::Color colour, const sf::RenderStates &states) {
        sf::ConvexShape shape(points.size());
        std::size_t i = 0;
        for (const sf::Vector2f p: points) {
            shape.setPoint(i++, p);
        }
        shape.setFillColor(colour);
        target.draw(shape, states);
    }

    // A flat-ended thick line.
    void line(sf::RenderTarget &target, sf::Vector2f a, sf::Vector2f b, const float width,
              const sf::Color colour, const sf::RenderStates &states) {
        const float dx = b.x - a.x, dy = b.y - a.y;
        const float length = std::hypot(dx, dy);
        if (length < 1.f) {
            return;
        }
        const sf::Vector2f side{-dy / length * width / 2.f, dx / length * width / 2.f};
        polygon(target, {a + side, b + side, b - side, a - side}, colour, states);
    }

    // A shaft that stops where the head starts, and a triangular head.
    void arrow(sf::RenderTarget &target, sf::Vector2f a, sf::Vector2f b, const float width,
               const float head, const sf::Color colour, const sf::RenderStates &states) {
        const float dx = b.x - a.x, dy = b.y - a.y;
        const float length = std::hypot(dx, dy);
        if (length < 1.f) {
            return;
        }
        const sf::Vector2f along{dx / length, dy / length};
        const sf::Vector2f across{-along.y, along.x};
        const sf::Vector2f base = b - along * head;

        polygon(target, {a + across * (width / 2.f), base + across * (width / 2.f),
                         base - across * (width / 2.f), a - across * (width / 2.f)}, colour, states);
        polygon(target, {b, base + across * (head * WING), base - across * (head * WING)}, colour, states);
    }
}

void ArrowRenderer::drawAll(sf::RenderTarget &target, const ArrowSet &arrows, const bool flipped,
                            const float squareSize, const sf::Color colour,
                            const sf::RenderStates &states) {
    const float k = squareSize / BoardConstants::REFERENCE_SQUARE_SIZE;
    for (const auto &[from, to]: arrows.items()) {
        const std::vector<ArrowPoint> path = arrowPath(from, to, flipped);
        std::vector<sf::Vector2f> points;
        points.reserve(path.size());
        for (const ArrowPoint &p: path) {
            points.emplace_back(p.x * squareSize, p.y * squareSize);
        }
        // Every part but the last is a plain bar; the last part has the head.
        for (std::size_t i = 0; i + 1 < points.size(); ++i) {
            if (i + 2 == points.size()) {
                arrow(target, points[i], points[i + 1], WIDTH * k, HEAD * k, colour, states);
            } else {
                line(target, points[i], points[i + 1], WIDTH * k, colour, states);
            }
        }
    }
}

void ArrowRenderer::draw(sf::RenderTarget &target, const BoardLayout &layout, const ArrowSet &arrows,
                         const std::string &arrowTheme) {
    if (arrows.empty()) {
        return;
    }
    const sf::Color colour = theme::arrowColour(arrowTheme);
    const unsigned int size = static_cast<unsigned int>(std::lround(layout.boardSize));
    if (size == 0) {
        return;
    }

    const Key key{&arrows, arrows.revision(), arrowTheme, layout.flipped, size};
    if (!cached_ || !(*cached_ == key)) {
        cached_.reset();
        sf::ContextSettings settings;
        settings.antiAliasingLevel = 4;
        if (texture_.resize({size, size}, settings)) {
            // Clear to the arrow's own colour with no alpha, so antialiased
            // edges fade out without a dark fringe.
            texture_.clear({colour.r, colour.g, colour.b, 0});
            drawAll(texture_, arrows, layout.flipped, static_cast<float>(size) / BoardConstants::BOARD_SIZE,
                    colour, sf::RenderStates(sf::BlendNone));
            texture_.display();
            cached_ = key;
        }
    }

    if (cached_) {
        sf::Sprite sprite(texture_.getTexture());
        sprite.setPosition(layout.boardOrigin);
        sprite.setScale({layout.boardSize / static_cast<float>(size), layout.boardSize / static_cast<float>(size)});
        target.draw(sprite);
    } else {
        // No offscreen picture available: draw straight onto the target.
        drawAll(target, arrows, layout.flipped, layout.squareSize, colour,
                sf::RenderStates(sf::Transform().translate(layout.boardOrigin)));
    }
}
