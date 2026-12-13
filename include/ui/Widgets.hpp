#pragma once

// Drawing helpers shared by the menu screens and the in-game overlays.

#include <SFML/Graphics.hpp>

#include <string>

namespace ui {
    // UI scale for a window: 1.0 at the 852x766 design size.
    float scaleFor(sf::Vector2u windowSize);

    bool contains(const sf::FloatRect &rect, sf::Vector2f point);

    // A menu button: centred label with an optional smaller line under it.
    // `primary` gives it the green tint used for the main choice.
    void drawCard(sf::RenderTarget &target, const sf::Font &font,
                  const sf::FloatRect &rect, const std::string &label,
                  const std::string &sublabel, bool enabled, bool hovered,
                  bool focused, float scale, bool primary = false);

    // A pill button with a centred label. `accent` tints the fill and border.
    void drawButton(sf::RenderTarget &target, const sf::Font &font,
                    const sf::FloatRect &rect, const std::string &label,
                    sf::Color accent, bool enabled, bool hovered,
                    bool focused, float scale, unsigned int baseTextSize = 16);

    // Draws the focus ring around a rect.
    void drawFocusRing(sf::RenderTarget &target, const sf::FloatRect &rect,
                       float radius, float scale);
}
