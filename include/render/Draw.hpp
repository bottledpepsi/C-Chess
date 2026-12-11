#pragma once

// Small drawing helpers shared by the renderers: rounded rectangles and
// anchored text.

#include <SFML/Graphics.hpp>

#include <optional>
#include <string>

namespace draw {
    enum class Anchor {
        TopLeft,
        TopCenter,
        TopRight,
        MidLeft,
        Center,
        MidRight
    };

    // A filled rectangle with rounded corners and an optional border drawn
    // inside its edge.
    void roundedRect(
        sf::RenderTarget &target,
        const sf::FloatRect &rect,
        float radius,
        sf::Color fill,
        std::optional<sf::Color> border = std::nullopt,
        float borderWidth = 1.f
    );

    // Draws `string` so that `anchor` of its visible bounds sits at `position`.
    void text(
        sf::RenderTarget &target,
        const sf::Font &font,
        const std::string &string,
        unsigned int characterSize,
        sf::Color colour,
        sf::Vector2f position,
        Anchor anchor = Anchor::TopLeft,
        bool bold = false
    );

    // Width the same text would take up, for layout.
    float textWidth(
        const sf::Font &font,
        const std::string &string,
        unsigned int characterSize,
        bool bold = false
    );

    // Character size for a design-size font of `baseSize`, at `scale`.
    unsigned int fontSize(float baseSize, float scale);
}
