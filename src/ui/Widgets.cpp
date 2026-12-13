#include "../../include/ui/Widgets.hpp"

#include <algorithm>

#include "../../include/render/BoardConstants.hpp"
#include "../../include/render/Draw.hpp"
#include "../../include/render/Theme.hpp"

namespace ui {
    float scaleFor(sf::Vector2u windowSize) {
        const float sx = static_cast<float>(windowSize.x) / BoardConstants::DESIGN_WIDTH;
        const float sy = static_cast<float>(windowSize.y) / BoardConstants::DESIGN_HEIGHT;
        return std::max(std::min(sx, sy), 0.1f);
    }

    bool contains(const sf::FloatRect &rect, sf::Vector2f point) {
        return rect.contains(point);
    }

    void drawFocusRing(sf::RenderTarget &target, const sf::FloatRect &rect,
                       float radius, float scale) {
        const float pad = 2.f * scale;
        const sf::FloatRect outer({rect.position.x - pad, rect.position.y - pad},
                                  {rect.size.x + 2.f * pad, rect.size.y + 2.f * pad});
        draw::roundedRect(target, outer, radius * scale, sf::Color::Transparent,
                          theme::FOCUS_RING, 3.f * scale);
    }

    void drawCard(sf::RenderTarget &target, const sf::Font &font,
                  const sf::FloatRect &rect, const std::string &label,
                  const std::string &sublabel, bool enabled, bool hovered,
                  bool focused, float scale, bool primary) {
        const bool hot = enabled && hovered;
        sf::Color fill = !enabled ? theme::MENU_BTN_DIS
                                  : (hot ? theme::MENU_BTN_HOV : theme::MENU_BTN_NORM);
        sf::Color border = hot ? theme::MENU_ACCENT : theme::MENU_BTN_BORDER;
        if (primary && enabled) {
            // The main choice gets a faint green tint and a green edge.
            fill = hot ? sf::Color(56, 72, 50) : sf::Color(44, 58, 40);
            border = hot ? theme::MENU_ACCENT_BRIGHT : theme::MENU_ACCENT;
        }
        const float radius = std::min(12.f * scale, rect.size.y / 2.f);
        draw::roundedRect(target, rect, radius, fill, border, (hot || primary) && enabled ? 2.f * scale : 1.f * scale);

        const float cx = rect.position.x + rect.size.x / 2.f;
        const bool hasSub = !sublabel.empty();
        const sf::Color textColour = enabled ? theme::MENU_TEXT : theme::MENU_TEXT_DIS;
        draw::text(target, font, label, draw::fontSize(hasSub ? 19.f : 17.f, scale),
                   hot ? theme::MENU_ACCENT_BRIGHT : textColour,
                   {cx, rect.position.y + rect.size.y * (hasSub ? 0.37f : 0.5f)},
                   draw::Anchor::Center, true);
        if (hasSub) {
            draw::text(target, font, sublabel, draw::fontSize(12.f, scale),
                       enabled ? theme::MENU_TEXT_SUB : theme::MENU_TEXT_DIS,
                       {cx, rect.position.y + rect.size.y * 0.71f}, draw::Anchor::Center);
        }

        if (focused) {
            drawFocusRing(target, rect, 12.f, scale);
        }
    }

    void drawButton(sf::RenderTarget &target, const sf::Font &font,
                    const sf::FloatRect &rect, const std::string &label,
                    sf::Color accent, bool enabled, bool hovered,
                    bool focused, float scale, unsigned int baseTextSize) {
        const bool hot = enabled && hovered;
        auto mix = [](sf::Color c, float k) {
            return sf::Color(static_cast<std::uint8_t>(std::min(255.f, c.r * k)),
                             static_cast<std::uint8_t>(std::min(255.f, c.g * k)),
                             static_cast<std::uint8_t>(std::min(255.f, c.b * k)));
        };
        const sf::Color fill = !enabled ? theme::MENU_BTN_DIS : mix(accent, hot ? 0.48f : 0.28f);
        const sf::Color border = !enabled ? theme::MENU_BTN_BORDER : (hot ? accent : mix(accent, 0.58f));
        draw::roundedRect(target, rect, 8.f * scale, fill, border, (hot ? 2.f : 1.f) * scale);
        draw::text(target, font, label, draw::fontSize(static_cast<float>(baseTextSize), scale),
                   enabled ? theme::MENU_TEXT : theme::MENU_TEXT_DIS,
                   {rect.position.x + rect.size.x / 2.f, rect.position.y + rect.size.y / 2.f},
                   draw::Anchor::Center, true);
        if (focused) {
            drawFocusRing(target, rect, 8.f, scale);
        }
    }
}
