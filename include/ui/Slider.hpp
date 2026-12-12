#pragma once

#include <SFML/Graphics.hpp>

namespace ui {
    // A horizontal slider. `track` is the line the knob travels along; the
    // clickable area is that line widened by the knob's size.
    void drawSlider(sf::RenderTarget &target, const sf::FloatRect &track, float value,
                    bool hovered, bool dragging, bool focused, float scale);

    // True if `mouse` is on the slider (track or knob).
    bool sliderHit(const sf::FloatRect &track, sf::Vector2f mouse, float scale);

    // The value 0..1 for a mouse x position, clamped to the track.
    float sliderValue(const sf::FloatRect &track, float mouseX);
}
