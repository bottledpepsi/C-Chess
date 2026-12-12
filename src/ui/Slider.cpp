#include "../../include/ui/Slider.hpp"

#include <algorithm>

#include "../../include/render/Draw.hpp"
#include "../../include/render/Theme.hpp"
#include "../../include/ui/Widgets.hpp"

namespace {
    constexpr float TRACK_THICKNESS = 6.f;
    constexpr float KNOB_RADIUS = 10.f;
}

namespace ui {
    float sliderValue(const sf::FloatRect &track, float mouseX) {
        if (track.size.x <= 0.f) {
            return 0.f;
        }
        return std::clamp((mouseX - track.position.x) / track.size.x, 0.f, 1.f);
    }

    bool sliderHit(const sf::FloatRect &track, sf::Vector2f mouse, float scale) {
        const float pad = (KNOB_RADIUS + 4.f) * scale;
        const sf::FloatRect area({track.position.x - pad, track.position.y - pad},
                                 {track.size.x + 2.f * pad, track.size.y + 2.f * pad});
        return area.contains(mouse);
    }

    void drawSlider(sf::RenderTarget &target, const sf::FloatRect &track, float value,
                    bool hovered, bool dragging, bool focused, float scale) {
        value = std::clamp(value, 0.f, 1.f);
        const float thickness = TRACK_THICKNESS * scale;
        const float cy = track.position.y + track.size.y / 2.f;

        const sf::FloatRect bar({track.position.x, cy - thickness / 2.f}, {track.size.x, thickness});
        draw::roundedRect(target, bar, thickness / 2.f, sf::Color(52, 52, 56));

        const float knobX = track.position.x + track.size.x * value;
        if (value > 0.f) {
            const sf::FloatRect fill({track.position.x, cy - thickness / 2.f},
                                     {knobX - track.position.x, thickness});
            draw::roundedRect(target, fill, thickness / 2.f, theme::MENU_ACCENT);
        }

        const float r = KNOB_RADIUS * scale * (dragging ? 1.12f : 1.f);
        const sf::FloatRect knob({knobX - r, cy - r}, {2.f * r, 2.f * r});
        draw::roundedRect(target, knob, r,
                          dragging || hovered ? theme::MENU_ACCENT_BRIGHT : sf::Color(225, 225, 225),
                          theme::MENU_ACCENT, 2.f * scale);
        if (focused) {
            drawFocusRing(target, knob, r, scale);
        }
    }
}
