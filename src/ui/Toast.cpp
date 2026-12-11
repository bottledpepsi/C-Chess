#include "../../include/ui/Toast.hpp"

#include <algorithm>

#include "../../include/render/Draw.hpp"

Toast::Toast(AssetManager &assets)
    : assets_(assets) {
}

void Toast::show(const std::string &message, float seconds) {
    message_ = message;
    duration_ = seconds;
    clock_.restart();
}

void Toast::draw(sf::RenderTarget &target, const BoardLayout &layout) {
    if (message_.empty()) {
        return;
    }
    const float elapsed = clock_.getElapsedTime().asSeconds();
    if (elapsed >= duration_) {
        message_.clear();
        return;
    }
    // Full strength, then a one-second fade.
    const float k = std::clamp(duration_ - elapsed, 0.f, 1.f);
    const auto alpha = static_cast<std::uint8_t>(235.f * k);

    const sf::Font &font = assets_.getFont("DejaVuSans");
    const unsigned int size = draw::fontSize(14.f, layout.scale);
    const float padX = 16.f * layout.scale, height = 34.f * layout.scale;
    const float width = draw::textWidth(font, message_, size) + 2.f * padX;
    const float cx = layout.boardOrigin.x + layout.boardSize / 2.f;
    const float y = layout.boardOrigin.y + layout.boardSize - height - 14.f * layout.scale;

    draw::roundedRect(target, sf::FloatRect({cx - width / 2.f, y}, {width, height}), 8.f * layout.scale,
                      sf::Color(20, 20, 20, alpha), sf::Color(90, 90, 90, alpha), 1.f * layout.scale);
    draw::text(target, font, message_, size, sf::Color(225, 225, 225, alpha),
               {cx, y + height / 2.f}, draw::Anchor::Center);
}
