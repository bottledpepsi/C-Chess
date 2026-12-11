#include "../../include/render/ClockRenderer.hpp"

#include "../../include/render/Draw.hpp"
#include "../../include/render/Theme.hpp"

namespace {
    // Design-size measurements, from the Python game.
    constexpr float CLOCK_W = 96.f;
    constexpr float CLOCK_H = 32.f;
    constexpr float MARGIN_RIGHT = 10.f;
    constexpr float MARGIN_BOTTOM = 4.f;
    constexpr float TOP_MARGIN_TOP = 24.f;   // below the button row at y = 2..20
    constexpr std::int64_t LOW_TIME_MS = 10000;
    const sf::Color LOW_TIME(220, 80, 80);
}

ClockRenderer::ClockRenderer(AssetManager &assets)
    : assets_(assets) {
}

void ClockRenderer::draw(sf::RenderTarget &target, const BoardLayout &layout, const Clock &clock,
                         chess::Color bottomOwner) {
    const float s = layout.scale;
    const float x = layout.panelPosition.x - (CLOCK_W + MARGIN_RIGHT) * s;

    const sf::FloatRect top({x, TOP_MARGIN_TOP * s}, {CLOCK_W * s, CLOCK_H * s});
    const sf::FloatRect bottom(
        {x, layout.bottomTrayPosition.y + layout.trayHeight - (CLOCK_H + MARGIN_BOTTOM) * s},
        {CLOCK_W * s, CLOCK_H * s});

    drawOne(target, layout, top, clock, ~bottomOwner);
    drawOne(target, layout, bottom, clock, bottomOwner);
}

void ClockRenderer::drawOne(sf::RenderTarget &target, const BoardLayout &layout, const sf::FloatRect &rect,
                            const Clock &clock, chess::Color color) {
    const bool flagged = clock.flagged() == color;
    const bool active = clock.active() == color && !clock.flagged();
    const bool low = clock.remaining(color) <= LOW_TIME_MS;

    sf::Color fill, border, text;
    if (flagged) {
        fill = sf::Color(50, 26, 26);
        border = text = LOW_TIME;
    } else if (active) {
        fill = sf::Color(40, 40, 38);
        border = theme::MENU_ACCENT_BRIGHT;
        text = low ? LOW_TIME : sf::Color(235, 235, 225);
    } else {
        fill = sf::Color(32, 32, 32);
        border = sf::Color(60, 60, 60);
        text = sf::Color(130, 130, 130);
    }

    draw::roundedRect(target, rect, 6.f * layout.scale, fill, border, (active ? 2.f : 1.f) * layout.scale);
    draw::text(target, assets_.getFont("DejaVuSans"),
               flagged ? "0:00" : Clock::format(clock.remaining(color)),
               draw::fontSize(18.f, layout.scale), text,
               {rect.position.x + rect.size.x / 2.f, rect.position.y + rect.size.y / 2.f},
               draw::Anchor::Center, true);
}
