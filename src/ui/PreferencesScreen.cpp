#include "../../include/ui/PreferencesScreen.hpp"

#include "../../include/render/Draw.hpp"
#include "../../include/render/Theme.hpp"
#include "../../include/ui/Slider.hpp"
#include "../../include/ui/Widgets.hpp"

#include <algorithm>
#include <string>

PreferencesScreen::PreferencesScreen(AssetManager &assets, const std::string &currentTheme, float volume)
    : assets_(assets), volume_(std::clamp(volume, 0.f, 1.f)) {
    choices_ = {
        {"white_green", "Green"},
        {"white_blue", "Blue"},
        {"white_red", "Red"},
        {"colorblind_safe", "Colour-blind safe"},
    };
    for (std::size_t i = 0; i < choices_.size(); ++i) {
        if (choices_[i].key == currentTheme) {
            selected_ = i;
        }
    }
}

const std::string &PreferencesScreen::theme() const {
    return choices_[selected_].key;
}

sf::FloatRect PreferencesScreen::swatchRect(std::size_t index, sf::Vector2u windowSize) const {
    const float scale = ui::scaleFor(windowSize);
    const float w = 190.f * scale, h = 110.f * scale, gap = 20.f * scale;
    const float gridW = 2.f * w + gap;
    const float x0 = static_cast<float>(windowSize.x) / 2.f - gridW / 2.f;
    const float y0 = 190.f * scale;
    const float col = static_cast<float>(index % 2);
    const float row = static_cast<float>(index / 2);
    return sf::FloatRect({x0 + col * (w + gap), y0 + row * (h + gap)}, {w, h});
}

float PreferencesScreen::volume() const {
    return volume_;
}

sf::FloatRect PreferencesScreen::volumeTrack(sf::Vector2u windowSize) const {
    const float scale = ui::scaleFor(windowSize);
    const float w = 400.f * scale;
    return sf::FloatRect({static_cast<float>(windowSize.x) / 2.f - w / 2.f, 520.f * scale}, {w, 20.f * scale});
}

PreferencesScreen::Action PreferencesScreen::handleMove(sf::Vector2f mouse, sf::Vector2u windowSize) {
    if (!draggingVolume_) {
        return Action::None;
    }
    volume_ = ui::sliderValue(volumeTrack(windowSize), mouse.x);
    return Action::VolumeChanged;
}

PreferencesScreen::Action PreferencesScreen::handleRelease() {
    if (!draggingVolume_) {
        return Action::None;
    }
    draggingVolume_ = false;
    return Action::VolumeCommitted;
}

sf::FloatRect PreferencesScreen::backRect(sf::Vector2u windowSize) const {
    const float scale = ui::scaleFor(windowSize);
    return sf::FloatRect({12.f * scale, 12.f * scale}, {90.f * scale, 36.f * scale});
}

PreferencesScreen::Action PreferencesScreen::handleClick(sf::Vector2f mouse, sf::Vector2u windowSize) {
    if (backRect(windowSize).contains(mouse)) {
        return Action::Back;
    }
    if (ui::sliderHit(volumeTrack(windowSize), mouse, ui::scaleFor(windowSize))) {
        draggingVolume_ = true;
        volume_ = ui::sliderValue(volumeTrack(windowSize), mouse.x);
        return Action::VolumeChanged;
    }
    for (std::size_t i = 0; i < choices_.size(); ++i) {
        if (swatchRect(i, windowSize).contains(mouse)) {
            const bool changed = i != selected_;
            selected_ = i;
            return changed ? Action::ThemeChanged : Action::None;
        }
    }
    return Action::None;
}

PreferencesScreen::Action PreferencesScreen::handleKey(sf::Keyboard::Key key, bool shift) {
    const int swatches = static_cast<int>(choices_.size());
    const int slider = swatches;           // focus index of the volume slider
    const int backIndex = swatches + 1;
    const int count = swatches + 2;
    switch (key) {
        case sf::Keyboard::Key::Escape:
            return Action::Back;
        case sf::Keyboard::Key::Tab:
            focus_ = (focus_ + (shift ? -1 : 1) + count) % count;
            break;
        case sf::Keyboard::Key::Right:
            if (focus_ == slider) {
                volume_ = std::min(1.f, volume_ + 0.05f);
                return Action::VolumeCommitted;
            }
            if (focus_ >= 0 && focus_ < swatches - 1) ++focus_;
            break;
        case sf::Keyboard::Key::Left:
            if (focus_ == slider) {
                volume_ = std::max(0.f, volume_ - 0.05f);
                return Action::VolumeCommitted;
            }
            if (focus_ > 0 && focus_ < swatches) --focus_;
            break;
        case sf::Keyboard::Key::Enter:
        case sf::Keyboard::Key::Space:
            if (focus_ == backIndex) {
                return Action::Back;
            }
            if (focus_ >= 0 && focus_ < swatches) {
                const bool changed = static_cast<std::size_t>(focus_) != selected_;
                selected_ = static_cast<std::size_t>(focus_);
                return changed ? Action::ThemeChanged : Action::None;
            }
            break;
        default:
            break;
    }
    return Action::None;
}

void PreferencesScreen::draw(sf::RenderTarget &target, sf::Vector2f mouse, sf::Vector2u windowSize) {
    const sf::Font &font = assets_.getFont("DejaVuSans");
    const float scale = ui::scaleFor(windowSize);
    const float cx = static_cast<float>(windowSize.x) / 2.f;
    const int swatches = static_cast<int>(choices_.size());

    draw::text(target, font, "Preferences", draw::fontSize(24.f, scale), theme::MENU_TEXT,
               {cx, 90.f * scale}, draw::Anchor::Center, true);
    draw::text(target, font, "Board theme", draw::fontSize(14.f, scale), theme::MENU_TEXT_SUB,
               {cx, 130.f * scale}, draw::Anchor::Center);

    for (std::size_t i = 0; i < choices_.size(); ++i) {
        const sf::FloatRect rect = swatchRect(i, windowSize);
        const bool isSelected = i == selected_;
        const bool hovered = rect.contains(mouse);
        draw::roundedRect(target, rect, 12.f * scale,
                          isSelected ? sf::Color(46, 68, 42) : (hovered ? sf::Color(42, 42, 48) : sf::Color(30, 30, 34)),
                          isSelected ? theme::MENU_ACCENT_BRIGHT
                                     : (hovered ? sf::Color(90, 90, 90) : sf::Color(62, 62, 68)),
                          (isSelected || hovered ? 2.f : 1.f) * scale);

        // A 4x2 sample of the board colours.
        const theme::BoardColours colours = theme::boardColours(choices_[i].key);
        const float cell = 16.f * scale;
        const float sx = rect.position.x + rect.size.x / 2.f - 2.f * cell;
        const float sy = rect.position.y + 14.f * scale;
        for (int r = 0; r < 2; ++r) {
            for (int c = 0; c < 4; ++c) {
                sf::RectangleShape square({cell, cell});
                square.setPosition({sx + static_cast<float>(c) * cell, sy + static_cast<float>(r) * cell});
                square.setFillColor((r + c) % 2 == 0 ? colours.light : colours.dark);
                target.draw(square);
            }
        }
        draw::text(target, font, choices_[i].label, draw::fontSize(15.f, scale),
                   isSelected ? theme::MENU_ACCENT_BRIGHT : theme::MENU_TEXT,
                   {rect.position.x + rect.size.x / 2.f, rect.position.y + rect.size.y - 26.f * scale},
                   draw::Anchor::Center, true);
        if (focus_ == static_cast<int>(i)) {
            ui::drawFocusRing(target, rect, 12.f, scale);
        }
    }

    // Volume
    const sf::FloatRect track = volumeTrack(windowSize);
    draw::text(target, font, "Volume", draw::fontSize(14.f, scale), theme::MENU_TEXT_SUB,
               {track.position.x, track.position.y - 22.f * scale}, draw::Anchor::MidLeft);
    draw::text(target, font, std::to_string(static_cast<int>(volume_ * 100.f + 0.5f)) + "%",
               draw::fontSize(14.f, scale), theme::MENU_TEXT,
               {track.position.x + track.size.x, track.position.y - 22.f * scale},
               draw::Anchor::MidRight, true);
    ui::drawSlider(target, track, volume_, ui::sliderHit(track, mouse, scale), draggingVolume_,
                   focus_ == swatches, scale);

    const sf::FloatRect back = backRect(windowSize);
    draw::text(target, font, "< Back", draw::fontSize(14.f, scale),
               back.contains(mouse) ? theme::MENU_TEXT : theme::MENU_TEXT_SUB,
               {back.position.x + 6.f * scale, back.position.y + back.size.y / 2.f},
               draw::Anchor::MidLeft, true);
    if (focus_ == swatches + 1) {
        ui::drawFocusRing(target, back, 8.f, scale);
    }
}
