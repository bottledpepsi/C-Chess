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
                  bool focused, float scale) {
        const bool hot = enabled && hovered;
        const sf::Color fill = !enabled ? theme::MENU_BTN_DIS
                                        : (hot ? theme::MENU_BTN_HOV : theme::MENU_BTN_NORM);
        const sf::Color border = hot ? theme::MENU_ACCENT : theme::MENU_BTN_BORDER;
        draw::roundedRect(target, rect, 14.f * scale, fill, border, hot ? 2.f * scale : 1.f * scale);

        // Accent badge at the left, standing in for Python's icon glyphs.
        const float badgeR = 24.f * scale;
        const sf::Vector2f badge{rect.position.x + 14.f * scale + badgeR, rect.position.y + rect.size.y / 2.f};
        const sf::Color accent = enabled ? theme::MENU_ACCENT : theme::MENU_TEXT_DIS;
        draw::roundedRect(target,
                          sf::FloatRect({badge.x - badgeR, badge.y - badgeR}, {badgeR * 2.f, badgeR * 2.f}),
                          badgeR, sf::Color(24, 24, 28), accent, 2.f * scale);
        draw::roundedRect(target,
                          sf::FloatRect({badge.x - 6.f * scale, badge.y - 6.f * scale}, {12.f * scale, 12.f * scale}),
                          6.f * scale, accent);

        const sf::Color textColour = enabled ? theme::MENU_TEXT : theme::MENU_TEXT_DIS;
        draw::text(target, font, label, draw::fontSize(20.f, scale), textColour,
                   {rect.position.x + 84.f * scale, rect.position.y + 18.f * scale},
                   draw::Anchor::TopLeft, true);
        draw::text(target, font, sublabel, draw::fontSize(13.f, scale),
                   enabled ? theme::MENU_TEXT_SUB : theme::MENU_TEXT_DIS,
                   {rect.position.x + 84.f * scale, rect.position.y + 50.f * scale},
                   draw::Anchor::TopLeft);

        draw::text(target, font, ">", draw::fontSize(22.f, scale),
                   hot ? theme::MENU_ACCENT : theme::MENU_TEXT_SUB,
                   {rect.position.x + rect.size.x - 18.f * scale, rect.position.y + rect.size.y / 2.f},
                   draw::Anchor::MidRight, true);

        if (focused) {
            drawFocusRing(target, rect, 14.f, scale);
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
