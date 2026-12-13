#pragma once

#include <SFML/Graphics.hpp>

#include <cstddef>
#include <optional>
#include <string>

#include "../core/Arrows.hpp"
#include "BoardLayout.hpp"

// Draws the annotation arrows over the board. Like the Python game, all the
// arrows are drawn into one picture that replaces its pixels rather than
// blending them, so where two arrows cross the colour stays the same instead
// of getting darker. The picture is reused until the arrows, colour, board
// direction or board size change.
class ArrowRenderer {
public:
    void draw(sf::RenderTarget &target, const BoardLayout &layout, const ArrowSet &arrows,
              const std::string &arrowTheme);

private:
    struct Key {
        const ArrowSet *set = nullptr;
        std::size_t revision = 0;
        std::string theme;
        bool flipped = false;
        unsigned int size = 0;

        bool operator==(const Key &) const = default;
    };

    sf::RenderTexture texture_;
    std::optional<Key> cached_;

    // Draws every arrow with `colour` onto `target`, `squareSize` pixels per square.
    static void drawAll(sf::RenderTarget &target, const ArrowSet &arrows, bool flipped,
                        float squareSize, sf::Color colour, const sf::RenderStates &states);
};
