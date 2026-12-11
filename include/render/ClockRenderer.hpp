#pragma once

#include <SFML/Graphics.hpp>

#include "../app/AssetManager.hpp"
#include "../core/Clock.hpp"
#include "BoardLayout.hpp"

// Draws both clocks inside the trays, right-aligned against the panel.
class ClockRenderer {
public:
    explicit ClockRenderer(AssetManager &assets);

    // `bottomOwner` is the colour whose tray is at the bottom of the screen.
    void draw(sf::RenderTarget &target, const BoardLayout &layout, const Clock &clock,
              chess::Color bottomOwner);

private:
    AssetManager &assets_;

    void drawOne(sf::RenderTarget &target, const BoardLayout &layout, const sf::FloatRect &rect,
                 const Clock &clock, chess::Color color);
};
