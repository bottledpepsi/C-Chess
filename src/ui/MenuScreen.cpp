#include "../../include/ui/MenuScreen.hpp"
#include <algorithm>

#include "../../include/render/Draw.hpp"
#include "../../include/render/Theme.hpp"
#include "../../include/ui/Widgets.hpp"

namespace {
    const sf::Color LINK(88, 166, 255);
    const sf::Color LINK_HOVER(150, 205, 255);

    constexpr float CARD_W = 460.f;
    constexpr float CARD_H = 72.f;
    constexpr float CARD_GAP = 12.f;
    constexpr float CARDS_TOP = 196.f;
}

MenuScreen::MenuScreen(AssetManager &assets)
    : assets_(assets) {
    rebuild(false, true, "");
}

// Top to bottom: continue what you had, start something new, settings, leave.
void MenuScreen::rebuild(bool hasSave, bool readable, const std::string &detail) {
    items_.clear();
    if (hasSave) {
        items_.push_back({Action::Resume, "Resume Game", detail, readable});
    }
    items_.push_back({Action::PlayFriend, "Play a Friend", "Two players, one board", true});
    items_.push_back({Action::None, "Play the Computer", "Coming soon", false});
    items_.push_back({Action::Preferences, "Preferences", "Board colours", true});
    items_.push_back({Action::Quit, "Quit", "Close the game", true});
    focus_ = -1;
}

void MenuScreen::setSave(bool exists, bool readable, const std::string &detail) {
    rebuild(exists, readable, detail);
}

void MenuScreen::setNotice(const std::string &notice) {
    notice_ = notice;
}

void MenuScreen::setWebsite(const std::string &url) {
    websiteUrl_ = url;
}

// The link reads as the address without its "https://".
std::string MenuScreen::linkText() const {
    const std::size_t scheme = websiteUrl_.find("://");
    return scheme == std::string::npos ? websiteUrl_ : websiteUrl_.substr(scheme + 3);
}

sf::FloatRect MenuScreen::cardRect(std::size_t index, sf::Vector2u windowSize) const {
    const float scale = ui::scaleFor(windowSize);
    const float w = CARD_W * scale;
    const float h = CARD_H * scale;
    const float x = static_cast<float>(windowSize.x) / 2.f - w / 2.f;
    const float y = CARDS_TOP * scale + static_cast<float>(index) * (h + CARD_GAP * scale);
    return sf::FloatRect({x, y}, {w, h});
}

sf::FloatRect MenuScreen::linkRect(sf::Vector2u windowSize) const {
    const float scale = ui::scaleFor(windowSize);
    const sf::Font &font = assets_.getFont("DejaVuSans");
    const float w = draw::textWidth(font, linkText(), draw::fontSize(14.f, scale));
    const float h = 24.f * scale;
    const float cx = static_cast<float>(windowSize.x) / 2.f;
    const float cy = static_cast<float>(windowSize.y) - 26.f * scale;
    return sf::FloatRect({cx - w / 2.f - 6.f * scale, cy - h / 2.f}, {w + 12.f * scale, h});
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
    if (!websiteUrl_.empty() && linkRect(windowSize).contains(mouse)) {
        return Action::OpenWebsite;
    }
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

    const float bottom = static_cast<float>(windowSize.y);
    draw::text(target, font, "Tab to navigate  -  Enter to select  -  F11 for fullscreen",
               draw::fontSize(12.f, scale), theme::MENU_TEXT_SUB,
               {cx, bottom - 58.f * scale}, draw::Anchor::Center);

    // The website link: link-blue and underlined.
    if (!websiteUrl_.empty()) {
        const sf::FloatRect rect = linkRect(windowSize);
        const sf::Color colour = rect.contains(mouse) ? LINK_HOVER : LINK;
        const unsigned int size = draw::fontSize(14.f, scale);
        const float textW = draw::textWidth(font, linkText(), size);
        const float y = rect.position.y + rect.size.y / 2.f;
        draw::text(target, font, linkText(), size, colour, {cx, y}, draw::Anchor::Center);

        const float thickness = std::max(1.f, scale);
        sf::RectangleShape underline({textW, thickness});
        underline.setPosition({cx - textW / 2.f, y + static_cast<float>(size) * 0.62f});
        underline.setFillColor(colour);
        target.draw(underline);
    }
}
