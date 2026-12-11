#include "../../include/ui/MenuScreen.hpp"

#include "../../include/render/Draw.hpp"
#include "../../include/render/Theme.hpp"
#include "../../include/ui/Widgets.hpp"

MenuScreen::MenuScreen(AssetManager &assets)
    : assets_(assets) {
    rebuild(false, true, "");
}

void MenuScreen::rebuild(bool hasSave, bool readable, const std::string &detail) {
    items_.clear();
    if (hasSave) {
        items_.push_back({Action::Resume, "Resume Game", detail, readable});
    }
    items_.push_back({Action::PlayFriend, "Play a Friend", "Two players, one board", true});
    items_.push_back({Action::None, "Play the Computer", "Coming soon", false});
    items_.push_back({Action::Quit, "Quit", "Close the game", true});
    focus_ = -1;
}

void MenuScreen::setSave(bool exists, bool readable, const std::string &detail) {
    rebuild(exists, readable, detail);
}

void MenuScreen::setNotice(const std::string &notice) {
    notice_ = notice;
}

sf::FloatRect MenuScreen::cardRect(std::size_t index, sf::Vector2u windowSize) const {
    const float scale = ui::scaleFor(windowSize);
    const float w = 460.f * scale;
    const float h = 84.f * scale;
    const float gap = 16.f * scale;
    const float x = static_cast<float>(windowSize.x) / 2.f - w / 2.f;
    const float y = 200.f * scale + static_cast<float>(index) * (h + gap);
    return sf::FloatRect({x, y}, {w, h});
}

void MenuScreen::moveFocus(int step) {
    const int count = static_cast<int>(items_.size());
    int next = focus_;
    for (int tries = 0; tries < count; ++tries) {
        next = (next + step + count) % count;
        if (items_[static_cast<std::size_t>(next)].enabled) {
            focus_ = next;
            return;
        }
    }
}

MenuScreen::Action MenuScreen::handleClick(sf::Vector2f mouse, sf::Vector2u windowSize) {
    for (std::size_t i = 0; i < items_.size(); ++i) {
        if (items_[i].enabled && cardRect(i, windowSize).contains(mouse)) {
            return items_[i].action;
        }
    }
    return Action::None;
}

MenuScreen::Action MenuScreen::handleKey(sf::Keyboard::Key key, bool shift) {
    switch (key) {
        case sf::Keyboard::Key::Tab:
            moveFocus(shift ? -1 : 1);
            break;
        case sf::Keyboard::Key::Down:
            moveFocus(1);
            break;
        case sf::Keyboard::Key::Up:
            moveFocus(-1);
            break;
        case sf::Keyboard::Key::Enter:
        case sf::Keyboard::Key::Space:
            if (focus_ >= 0) {
                return items_[static_cast<std::size_t>(focus_)].action;
            }
            break;
        default:
            break;
    }
    return Action::None;
}

void MenuScreen::draw(sf::RenderTarget &target, sf::Vector2f mouse, sf::Vector2u windowSize) {
    const sf::Font &font = assets_.getFont("DejaVuSans");
    const float scale = ui::scaleFor(windowSize);
    const float cx = static_cast<float>(windowSize.x) / 2.f;

    draw::text(target, font, "C-Chess", draw::fontSize(48.f, scale), theme::MENU_ACCENT,
               {cx, 78.f * scale}, draw::Anchor::Center, true);
    draw::text(target, font, "Pick how you want to play", draw::fontSize(16.f, scale),
               theme::MENU_TEXT_SUB, {cx, 122.f * scale}, draw::Anchor::Center);

    // Checker banner under the title, as in the Python menu.
    const float cell = 14.f * scale;
    const int cells = 20;
    const float bannerX = cx - cell * static_cast<float>(cells) / 2.f;
    for (int row = 0; row < 2; ++row) {
        for (int col = 0; col < cells; ++col) {
            const bool light = (row + col) % 2 == 0;
            sf::RectangleShape square({cell, cell});
            square.setPosition({bannerX + static_cast<float>(col) * cell,
                                142.f * scale + static_cast<float>(row) * cell});
            square.setFillColor(light ? sf::Color(238, 238, 210) : theme::MENU_ACCENT);
            target.draw(square);
        }
    }

    if (!notice_.empty()) {
        draw::text(target, font, notice_, draw::fontSize(14.f, scale), sf::Color(220, 140, 120),
                   {cx, 178.f * scale}, draw::Anchor::Center);
    }

    for (std::size_t i = 0; i < items_.size(); ++i) {
        const sf::FloatRect rect = cardRect(i, windowSize);
        ui::drawCard(target, font, rect, items_[i].label, items_[i].sublabel,
                     items_[i].enabled, rect.contains(mouse),
                     focus_ == static_cast<int>(i), scale);
    }

    draw::text(target, font, "Tab to navigate  -  Enter to select  -  F11 for fullscreen",
               draw::fontSize(12.f, scale), theme::MENU_TEXT_SUB,
               {cx, static_cast<float>(windowSize.y) - 28.f * scale}, draw::Anchor::Center);
}
