#include "../../include/ui/TimeControlScreen.hpp"

#include "../../include/render/Draw.hpp"
#include "../../include/render/Theme.hpp"
#include "../../include/ui/Widgets.hpp"

namespace {
    constexpr std::size_t COLS = 3;
}

TimeControlScreen::TimeControlScreen(AssetManager &assets)
    : assets_(assets) {
}

const TimeControl &TimeControlScreen::selected() const {
    return timeControls()[selected_];
}

void TimeControlScreen::select(const std::string &key) {
    const auto &list = timeControls();
    for (std::size_t i = 0; i < list.size(); ++i) {
        if (list[i].key == key) {
            selected_ = i;
        }
    }
}

int TimeControlScreen::focusCount() const {
    return static_cast<int>(timeControls().size()) + 2;
}

sf::FloatRect TimeControlScreen::presetRect(std::size_t index, sf::Vector2u windowSize) const {
    const float scale = ui::scaleFor(windowSize);
    const float cardW = 150.f * scale, cardH = 100.f * scale, gap = 20.f * scale;
    const float gridW = static_cast<float>(COLS) * cardW + static_cast<float>(COLS - 1) * gap;
    const float x0 = static_cast<float>(windowSize.x) / 2.f - gridW / 2.f;
    const float y0 = 170.f * scale;
    const float col = static_cast<float>(index % COLS);
    const float row = static_cast<float>(index / COLS);
    return sf::FloatRect({x0 + col * (cardW + gap), y0 + row * (cardH + gap)}, {cardW, cardH});
}

sf::FloatRect TimeControlScreen::startRect(sf::Vector2u windowSize) const {
    const float scale = ui::scaleFor(windowSize);
    const float gridBottom = 170.f * scale + 2.f * 100.f * scale + 20.f * scale;
    const float w = 200.f * scale, h = 48.f * scale;
    return sf::FloatRect({static_cast<float>(windowSize.x) / 2.f - w / 2.f, gridBottom + 48.f * scale}, {w, h});
}

sf::FloatRect TimeControlScreen::backRect(sf::Vector2u windowSize) const {
    const float scale = ui::scaleFor(windowSize);
    return sf::FloatRect({12.f * scale, 12.f * scale}, {90.f * scale, 36.f * scale});
}

TimeControlScreen::Action TimeControlScreen::handleClick(sf::Vector2f mouse, sf::Vector2u windowSize) {
    if (backRect(windowSize).contains(mouse)) {
        return Action::Back;
    }
    if (startRect(windowSize).contains(mouse)) {
        return Action::Start;
    }
    for (std::size_t i = 0; i < timeControls().size(); ++i) {
        if (presetRect(i, windowSize).contains(mouse)) {
            selected_ = i;
            return Action::None;
        }
    }
    return Action::None;
}

TimeControlScreen::Action TimeControlScreen::handleKey(sf::Keyboard::Key key, bool shift) {
    const int count = focusCount();
    const int presets = static_cast<int>(timeControls().size());
    switch (key) {
        case sf::Keyboard::Key::Escape:
            return Action::Back;
        case sf::Keyboard::Key::Tab:
            focus_ = (focus_ + (shift ? -1 : 1) + count) % count;
            break;
        case sf::Keyboard::Key::Right:
            if (focus_ >= 0 && focus_ < presets - 1) ++focus_;
            break;
        case sf::Keyboard::Key::Left:
            if (focus_ > 0 && focus_ < presets) --focus_;
            break;
        case sf::Keyboard::Key::Enter:
        case sf::Keyboard::Key::Space:
            if (focus_ >= 0 && focus_ < presets) {
                selected_ = static_cast<std::size_t>(focus_);
            } else if (focus_ == presets) {
                return Action::Start;
            } else if (focus_ == presets + 1) {
                return Action::Back;
            } else {
                return Action::Start;  // nothing focused: Enter starts, as in the Python game
            }
            break;
        default:
            break;
    }
    return Action::None;
}

void TimeControlScreen::draw(sf::RenderTarget &target, sf::Vector2f mouse, sf::Vector2u windowSize) {
    const sf::Font &font = assets_.getFont("DejaVuSans");
    const float scale = ui::scaleFor(windowSize);
    const float cx = static_cast<float>(windowSize.x) / 2.f;
    const int presets = static_cast<int>(timeControls().size());

    draw::text(target, font, "LOCAL PLAY  -  PLAYER VS PLAYER", draw::fontSize(13.f, scale),
               theme::MENU_ACCENT, {cx, 86.f * scale}, draw::Anchor::Center, true);
    draw::text(target, font, "Choose a time control", draw::fontSize(24.f, scale),
               theme::MENU_TEXT, {cx, 120.f * scale}, draw::Anchor::Center, true);

    for (std::size_t i = 0; i < timeControls().size(); ++i) {
        const sf::FloatRect rect = presetRect(i, windowSize);
        const bool isSelected = i == selected_;
        const bool hovered = rect.contains(mouse);
        const sf::Color fill = isSelected ? sf::Color(46, 68, 42)
                                          : (hovered ? sf::Color(42, 42, 48) : sf::Color(30, 30, 34));
        const sf::Color border = isSelected ? theme::MENU_ACCENT_BRIGHT
                                            : (hovered ? sf::Color(90, 90, 90) : sf::Color(62, 62, 68));
        draw::roundedRect(target, rect, 12.f * scale, fill, border,
                          (isSelected || hovered ? 2.f : 1.f) * scale);
        const sf::Vector2f centre{rect.position.x + rect.size.x / 2.f, rect.position.y + rect.size.y / 2.f};
        draw::text(target, font, timeControls()[i].label, draw::fontSize(20.f, scale),
                   isSelected ? theme::MENU_ACCENT_BRIGHT : theme::MENU_TEXT,
                   {centre.x, centre.y - 14.f * scale}, draw::Anchor::Center, true);
        draw::text(target, font, timeControls()[i].sublabel, draw::fontSize(13.f, scale),
                   theme::MENU_TEXT_SUB, {centre.x, centre.y + 22.f * scale}, draw::Anchor::Center);
        if (focus_ == static_cast<int>(i)) {
            ui::drawFocusRing(target, rect, 12.f, scale);
        }
    }

    const sf::FloatRect start = startRect(windowSize);
    ui::drawButton(target, font, start, "Start Game", theme::MENU_ACCENT, true,
                   start.contains(mouse), focus_ == presets, scale, 18);

    const sf::FloatRect back = backRect(windowSize);
    draw::text(target, font, "< Back", draw::fontSize(14.f, scale),
               back.contains(mouse) ? theme::MENU_TEXT : theme::MENU_TEXT_SUB,
               {back.position.x + 6.f * scale, back.position.y + back.size.y / 2.f},
               draw::Anchor::MidLeft, true);
    if (focus_ == presets + 1) {
        ui::drawFocusRing(target, back, 8.f, scale);
    }
}
