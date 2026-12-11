#include "../../include/ui/ActionBar.hpp"

#include <algorithm>

#include "../../include/render/Draw.hpp"
#include "../../include/render/Theme.hpp"

namespace {
    constexpr float BUTTON_HEIGHT = 18.f;
    constexpr float BUTTON_GAP = 6.f;
    constexpr float TOP_MARGIN = 2.f;

    sf::Color scaled(sf::Color c, float k) {
        auto f = [k](std::uint8_t v) { return static_cast<std::uint8_t>(std::min(255.f, v * k)); };
        return sf::Color(f(c.r), f(c.g), f(c.b));
    }
}

ActionBar::ActionBar(AssetManager &assets)
    : assets_(assets) {
    // Left to right, as in the Python game (its analysis button comes later).
    entries_ = {
        {Action::Resign, "Resign", 62.f, sf::Color(140, 85, 45), true},
        {Action::OfferDraw, "Offer Draw", 92.f, sf::Color(110, 100, 55), true},
        {Action::Menu, "Menu", 76.f, sf::Color::Transparent, false},
    };
}

sf::FloatRect ActionBar::rectFor(std::size_t index, const BoardLayout &layout) const {
    // Right edge sits 6 design pixels left of the history panel; later
    // entries are closer to the panel.
    float right = layout.panelPosition.x - BUTTON_GAP * layout.scale;
    for (std::size_t i = entries_.size(); i-- > index;) {
        const float w = entries_[i].width * layout.scale;
        if (i == index) {
            return sf::FloatRect({right - w, TOP_MARGIN * layout.scale},
                                 {w, BUTTON_HEIGHT * layout.scale});
        }
        right -= w + BUTTON_GAP * layout.scale;
    }
    return {};
}

ActionBar::Action ActionBar::hitTest(sf::Vector2f mouse, const BoardLayout &layout, bool gameActive) const {
    for (std::size_t i = 0; i < entries_.size(); ++i) {
        if (entries_[i].needsActiveGame && !gameActive) {
            continue;
        }
        if (rectFor(i, layout).contains(mouse)) {
            return entries_[i].action;
        }
    }
    return Action::None;
}

void ActionBar::draw(sf::RenderTarget &target, const BoardLayout &layout, sf::Vector2f mouse, bool gameActive) {
    const sf::Font &font = assets_.getFont("DejaVuSans");

    for (std::size_t i = 0; i < entries_.size(); ++i) {
        const Entry &entry = entries_[i];
        const sf::FloatRect rect = rectFor(i, layout);
        const bool enabled = !entry.needsActiveGame || gameActive;
        const bool hot = enabled && rect.contains(mouse);

        sf::Color fill, border, text;
        if (!enabled) {
            fill = sf::Color(36, 36, 36);
            border = sf::Color(52, 52, 52);
            text = sf::Color(90, 90, 90);
        } else if (entry.accent == sf::Color::Transparent) {
            fill = hot ? sf::Color(52, 52, 52) : sf::Color(42, 42, 42);
            border = hot ? sf::Color(90, 90, 90) : sf::Color(62, 62, 62);
            text = hot ? sf::Color(210, 210, 210) : sf::Color(140, 140, 140);
        } else {
            fill = scaled(entry.accent, hot ? 0.48f : 0.28f);
            border = hot ? entry.accent : scaled(entry.accent, 0.58f);
            text = hot ? sf::Color(230, 215, 200) : sf::Color(190, 170, 150);
        }

        draw::roundedRect(target, rect, 6.f * layout.scale, fill, border, 1.f * layout.scale);
        draw::text(target, font, entry.label, draw::fontSize(11.f, layout.scale), text,
                   {rect.position.x + rect.size.x / 2.f, rect.position.y + rect.size.y / 2.f},
                   draw::Anchor::Center);
    }
}
