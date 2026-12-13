#include "../../include/ui/MenuScreen.hpp"
#include <algorithm>
#include <cmath>

#include "../../include/render/Draw.hpp"
#include "../../include/render/Theme.hpp"
#include "../../include/ui/Widgets.hpp"

namespace {
    const sf::Color LINK(88, 166, 255);
    const sf::Color LINK_HOVER(150, 205, 255);

    // Design-pixel sizes. Everything is multiplied by the window scale.
    constexpr float TITLE_SIZE = 56.f;
    constexpr float MAIN_W = 400.f;
    constexpr float MAIN_H = 64.f;
    constexpr float MAIN_GAP = 14.f;
    constexpr float SMALL_H = 48.f;
    constexpr float SMALL_GAP = 14.f;
    constexpr float HEADER_H = 112.f;     // title, bar and subtitle
    constexpr float HEADER_GAP = 38.f;    // header to the first button
    constexpr float ROW_GAP = 24.f;       // main stack to the small row
}

MenuScreen::MenuScreen(AssetManager &assets)
    : assets_(assets) {
    rebuild(false, true, "");
}

// Top to bottom: continue what you had, start something new, then a small
// row with settings and quit.
void MenuScreen::rebuild(bool hasSave, bool readable, const std::string &detail) {
    items_.clear();
    if (hasSave) {
        items_.push_back({Action::Resume, "Resume Game", detail, readable, false});
    }
    items_.push_back({Action::PlayFriend, "Play a Friend", "Two players, one board", true, false});
    items_.push_back({Action::None, "Play the Computer", "Coming soon", false, false});
    items_.push_back({Action::Preferences, "Preferences", "", true, true});
    items_.push_back({Action::Quit, "Quit", "", true, true});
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

int MenuScreen::primaryIndex() const {
    for (std::size_t i = 0; i < items_.size(); ++i) {
        if (!items_[i].secondary && items_[i].enabled) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

// The whole block (title, buttons) is centred as one piece, a little above
// the middle so the website link at the bottom has room.
MenuScreen::Layout MenuScreen::layout(sf::Vector2u windowSize) const {
    const float scale = ui::scaleFor(windowSize);
    const float cx = static_cast<float>(windowSize.x) / 2.f;

    std::size_t mainCount = 0, smallCount = 0;
    for (const Item &item: items_) {
        (item.secondary ? smallCount : mainCount)++;
    }
    const float stackH = static_cast<float>(mainCount) * MAIN_H +
                         static_cast<float>(mainCount > 0 ? mainCount - 1 : 0) * MAIN_GAP;
    const float totalH = HEADER_H + HEADER_GAP + stackH + (smallCount > 0 ? ROW_GAP + SMALL_H : 0.f);

    const float top = std::max(24.f * scale,
                               (static_cast<float>(windowSize.y) - totalH * scale) / 2.f - 14.f * scale);

    Layout out;
    out.title = {cx, top + 30.f * scale};
    out.bar = sf::FloatRect({cx - 24.f * scale, top + 72.f * scale}, {48.f * scale, 4.f * scale});
    out.subtitle = {cx, top + 100.f * scale};
    out.notice = {cx, top + (HEADER_H + HEADER_GAP / 2.f - 2.f) * scale};

    const float mainW = MAIN_W * scale;
    const float mainLeft = cx - mainW / 2.f;
    const float stackTop = top + (HEADER_H + HEADER_GAP) * scale;
    const float smallTop = stackTop + (stackH + ROW_GAP) * scale;
    const float smallW = (MAIN_W - SMALL_GAP) / 2.f * scale;

    out.rects.reserve(items_.size());
    std::size_t mainIndex = 0, smallIndex = 0;
    for (const Item &item: items_) {
        if (item.secondary) {
            const float x = mainLeft + static_cast<float>(smallIndex) * (smallW + SMALL_GAP * scale);
            out.rects.push_back(sf::FloatRect({x, smallTop}, {smallW, SMALL_H * scale}));
            ++smallIndex;
        } else {
            const float y = stackTop + static_cast<float>(mainIndex) * (MAIN_H + MAIN_GAP) * scale;
            out.rects.push_back(sf::FloatRect({mainLeft, y}, {mainW, MAIN_H * scale}));
            ++mainIndex;
        }
    }
    return out;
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
    const Layout where = layout(windowSize);
    for (std::size_t i = 0; i < items_.size(); ++i) {
        if (items_[i].enabled && where.rects[i].contains(mouse)) {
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
        case sf::Keyboard::Key::Right:
            moveFocus(1);
            break;
        case sf::Keyboard::Key::Up:
        case sf::Keyboard::Key::Left:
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
    const Layout where = layout(windowSize);

    // Title in two colours. Both halves are placed with the same origin, so
    // they share one baseline; only the colour differs.
    {
        const unsigned int size = draw::fontSize(TITLE_SIZE, scale);
        const sf::String full = "C-Chess";
        sf::Text whole(font, full, size);
        whole.setStyle(sf::Text::Bold);
        const sf::FloatRect bounds = whole.getLocalBounds();
        const sf::Vector2f origin = {std::round(where.title.x - bounds.size.x / 2.f - bounds.position.x),
                                     std::round(where.title.y - bounds.size.y / 2.f - bounds.position.y)};
        whole.setPosition(origin);
        whole.setFillColor(theme::MENU_ACCENT);
        target.draw(whole);

        sf::Text lead(font, "C-", size);
        lead.setStyle(sf::Text::Bold);
        lead.setPosition(origin);
        lead.setFillColor(theme::MENU_TEXT);
        target.draw(lead);
    }

    draw::roundedRect(target, where.bar, where.bar.size.y / 2.f, theme::MENU_ACCENT);
    draw::text(target, font, "Pick how you want to play", draw::fontSize(15.f, scale),
               theme::MENU_TEXT_SUB, where.subtitle, draw::Anchor::Center);

    if (!notice_.empty()) {
        draw::text(target, font, notice_, draw::fontSize(13.f, scale), sf::Color(220, 140, 120),
                   where.notice, draw::Anchor::Center);
    }

    const int primary = primaryIndex();
    for (std::size_t i = 0; i < items_.size(); ++i) {
        const sf::FloatRect &rect = where.rects[i];
        ui::drawCard(target, font, rect, items_[i].label, items_[i].sublabel,
                     items_[i].enabled, rect.contains(mouse),
                     focus_ == static_cast<int>(i), scale,
                     static_cast<int>(i) == primary);
    }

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
