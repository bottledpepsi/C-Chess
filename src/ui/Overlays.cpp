#include "../../include/ui/Overlays.hpp"

#include <algorithm>
#include <string>
#include <sstream>

#include "../../include/render/Draw.hpp"
#include "../../include/ui/Slider.hpp"
#include "../../include/ui/Widgets.hpp"

namespace {
    // Greedy word wrap to `maxWidth` pixels.
    std::vector<std::string> wrap(const sf::Font &font, const std::string &text,
                                  unsigned int size, float maxWidth) {
        std::vector<std::string> lines;
        std::istringstream words(text);
        std::string word, line;
        while (words >> word) {
            const std::string trial = line.empty() ? word : line + " " + word;
            if (!line.empty() && draw::textWidth(font, trial, size) > maxWidth) {
                lines.push_back(line);
                line = word;
            } else {
                line = trial;
            }
        }
        if (!line.empty()) {
            lines.push_back(line);
        }
        return lines;
    }

    void dim(sf::RenderTarget &target, sf::Vector2u windowSize, std::uint8_t alpha) {
        sf::RectangleShape cover({static_cast<float>(windowSize.x), static_cast<float>(windowSize.y)});
        cover.setFillColor(sf::Color(0, 0, 0, alpha));
        target.draw(cover);
    }
}

Overlays::Overlays(AssetManager &assets)
    : assets_(assets) {
}

sf::FloatRect Overlays::confirmBox(sf::Vector2u windowSize) const {
    const float s = ui::scaleFor(windowSize);
    const float w = 380.f * s, h = 190.f * s;
    return sf::FloatRect({(static_cast<float>(windowSize.x) - w) / 2.f,
                          (static_cast<float>(windowSize.y) - h) / 2.f}, {w, h});
}

sf::FloatRect Overlays::cancelButton(sf::Vector2u windowSize) const {
    const float s = ui::scaleFor(windowSize);
    const sf::FloatRect box = confirmBox(windowSize);
    const float w = 140.f * s, h = 40.f * s, gap = 16.f * s;
    return sf::FloatRect({box.position.x + box.size.x / 2.f - w - gap / 2.f,
                          box.position.y + box.size.y - 56.f * s}, {w, h});
}

sf::FloatRect Overlays::confirmButton(sf::Vector2u windowSize) const {
    const float s = ui::scaleFor(windowSize);
    const sf::FloatRect box = confirmBox(windowSize);
    const float w = 140.f * s, h = 40.f * s, gap = 16.f * s;
    return sf::FloatRect({box.position.x + box.size.x / 2.f + gap / 2.f,
                          box.position.y + box.size.y - 56.f * s}, {w, h});
}

Overlays::ConfirmHit Overlays::hitConfirm(sf::Vector2f mouse, sf::Vector2u windowSize) const {
    if (confirmButton(windowSize).contains(mouse)) return ConfirmHit::Confirm;
    if (cancelButton(windowSize).contains(mouse)) return ConfirmHit::Cancel;
    return ConfirmHit::None;
}

void Overlays::drawConfirm(sf::RenderTarget &target, sf::Vector2u windowSize, sf::Vector2f mouse,
                           const std::string &title, const std::string &message,
                           const std::string &cancelLabel, const std::string &confirmLabel) {
    const sf::Font &font = assets_.getFont("DejaVuSans");
    const float s = ui::scaleFor(windowSize);
    dim(target, windowSize, 120);

    const sf::FloatRect box = confirmBox(windowSize);
    draw::roundedRect(target, box, 12.f * s, sf::Color(32, 30, 30), sf::Color(90, 78, 70), 1.f * s);

    const float cx = box.position.x + box.size.x / 2.f;
    draw::text(target, font, title, draw::fontSize(22.f, s), sf::Color(230, 220, 210),
               {cx, box.position.y + 34.f * s}, draw::Anchor::Center, true);

    const unsigned int bodySize = draw::fontSize(13.f, s);
    const auto lines = wrap(font, message, bodySize, box.size.x - 40.f * s);
    for (std::size_t i = 0; i < std::min<std::size_t>(lines.size(), 3); ++i) {
        draw::text(target, font, lines[i], bodySize, sf::Color(190, 180, 175),
                   {cx, box.position.y + (68.f + 18.f * static_cast<float>(i)) * s}, draw::Anchor::Center);
    }

    const sf::FloatRect cancel = cancelButton(windowSize);
    const bool cancelHot = cancel.contains(mouse);
    draw::roundedRect(target, cancel, 8.f * s,
                      cancelHot ? sf::Color(55, 55, 55) : sf::Color(42, 42, 42), sf::Color(90, 90, 90), 1.f * s);
    draw::text(target, font, cancelLabel, draw::fontSize(15.f, s), sf::Color(220, 220, 220),
               {cancel.position.x + cancel.size.x / 2.f, cancel.position.y + cancel.size.y / 2.f},
               draw::Anchor::Center, true);

    const sf::FloatRect yes = confirmButton(windowSize);
    const bool yesHot = yes.contains(mouse);
    draw::roundedRect(target, yes, 8.f * s,
                      yesHot ? sf::Color(110, 55, 45) : sf::Color(85, 42, 35), sf::Color(170, 90, 75), 1.f * s);
    draw::text(target, font, confirmLabel, draw::fontSize(15.f, s), sf::Color(240, 225, 220),
               {yes.position.x + yes.size.x / 2.f, yes.position.y + yes.size.y / 2.f},
               draw::Anchor::Center, true);
}

// The game menu is a narrow column with the same padding on every side.
// Offsets are in design pixels, measured from the top of the box.
namespace {
    constexpr float MENU_W = 280.f;
    constexpr float MENU_PAD = 24.f;
    constexpr float MENU_TITLE_Y = 36.f;
    constexpr float MENU_DIVIDER_Y = 62.f;
    constexpr float MENU_VOLUME_LABEL_Y = 86.f;
    constexpr float MENU_TRACK_Y = 98.f;
    constexpr float MENU_TRACK_H = 20.f;
    constexpr float MENU_BUTTON_Y = 134.f;
    constexpr float MENU_BUTTON_H = 40.f;
    constexpr float MENU_BUTTON_GAP = 10.f;
    constexpr float MENU_BUTTONS = 3.f;   // Save & Quit, Preferences, Resume
    constexpr float MENU_H = MENU_BUTTON_Y + MENU_BUTTONS * MENU_BUTTON_H +
                             (MENU_BUTTONS - 1.f) * MENU_BUTTON_GAP + MENU_PAD;
}

sf::FloatRect Overlays::menuBox(const BoardLayout &layout, sf::Vector2u windowSize) const {
    const float s = ui::scaleFor(windowSize);
    const float w = MENU_W * s, h = MENU_H * s;
    const float cx = layout.panelPosition.x / 2.f;  // centred over the board, not the panel
    return sf::FloatRect({cx - w / 2.f, static_cast<float>(windowSize.y) / 2.f - h / 2.f}, {w, h});
}

sf::FloatRect Overlays::menuButton(std::size_t index, const BoardLayout &layout, sf::Vector2u windowSize) const {
    const float s = ui::scaleFor(windowSize);
    const sf::FloatRect box = menuBox(layout, windowSize);
    const float h = MENU_BUTTON_H * s;
    return sf::FloatRect({box.position.x + MENU_PAD * s,
                          box.position.y + MENU_BUTTON_Y * s +
                          static_cast<float>(index) * (h + MENU_BUTTON_GAP * s)},
                         {box.size.x - 2.f * MENU_PAD * s, h});
}

sf::FloatRect Overlays::volumeTrack(const BoardLayout &layout, sf::Vector2u windowSize) const {
    const float s = ui::scaleFor(windowSize);
    const sf::FloatRect box = menuBox(layout, windowSize);
    return sf::FloatRect({box.position.x + MENU_PAD * s, box.position.y + MENU_TRACK_Y * s},
                         {box.size.x - 2.f * MENU_PAD * s, MENU_TRACK_H * s});
}

bool Overlays::onVolumeSlider(sf::Vector2f mouse, const BoardLayout &layout, sf::Vector2u windowSize) const {
    return ui::sliderHit(volumeTrack(layout, windowSize), mouse, ui::scaleFor(windowSize));
}

float Overlays::volumeAt(float mouseX, const BoardLayout &layout, sf::Vector2u windowSize) const {
    return ui::sliderValue(volumeTrack(layout, windowSize), mouseX);
}

Overlays::MenuHit Overlays::hitGameMenu(sf::Vector2f mouse, const BoardLayout &layout,
                                        sf::Vector2u windowSize) const {
    if (menuButton(0, layout, windowSize).contains(mouse)) return MenuHit::MainMenu;
    if (menuButton(1, layout, windowSize).contains(mouse)) return MenuHit::Preferences;
    if (menuButton(2, layout, windowSize).contains(mouse)) return MenuHit::Resume;
    return MenuHit::None;
}

void Overlays::drawGameMenu(sf::RenderTarget &target, const BoardLayout &layout, sf::Vector2u windowSize,
                            sf::Vector2f mouse, const std::string &mainMenuLabel, float volume,
                            bool draggingVolume) {
    const sf::Font &font = assets_.getFont("DejaVuSans");
    const float s = ui::scaleFor(windowSize);
    dim(target, windowSize, 200);

    const sf::FloatRect box = menuBox(layout, windowSize);
    draw::roundedRect(target, box, 14.f * s, sf::Color(30, 30, 30), sf::Color(66, 66, 66), 2.f * s);

    const float cx = box.position.x + box.size.x / 2.f;
    draw::text(target, font, "Game Menu", draw::fontSize(22.f, s), sf::Color(220, 220, 220),
               {cx, box.position.y + MENU_TITLE_Y * s}, draw::Anchor::Center, true);

    sf::RectangleShape divider({box.size.x - 2.f * MENU_PAD * s, std::max(1.f, s)});
    divider.setPosition({box.position.x + MENU_PAD * s, box.position.y + MENU_DIVIDER_Y * s});
    divider.setFillColor(sf::Color(62, 62, 62));
    target.draw(divider);

    // Volume
    const sf::FloatRect track = volumeTrack(layout, windowSize);
    const float labelY = box.position.y + MENU_VOLUME_LABEL_Y * s;
    draw::text(target, font, "Volume", draw::fontSize(13.f, s), sf::Color(150, 150, 150),
               {track.position.x, labelY}, draw::Anchor::MidLeft);
    draw::text(target, font, std::to_string(static_cast<int>(volume * 100.f + 0.5f)) + "%",
               draw::fontSize(13.f, s), sf::Color(220, 220, 220),
               {track.position.x + track.size.x, labelY}, draw::Anchor::MidRight, true);
    ui::drawSlider(target, track, volume, ui::sliderHit(track, mouse, s), draggingVolume, false, s);

    const sf::FloatRect first = menuButton(0, layout, windowSize);
    ui::drawButton(target, font, first, mainMenuLabel, sf::Color(65, 115, 65), true,
                   first.contains(mouse), false, s, 15);
    const sf::FloatRect second = menuButton(1, layout, windowSize);
    ui::drawButton(target, font, second, "Preferences", sf::Color(70, 70, 80), true,
                   second.contains(mouse), false, s, 15);
    const sf::FloatRect third = menuButton(2, layout, windowSize);
    ui::drawButton(target, font, third, "Resume", sf::Color(70, 70, 80), true,
                   third.contains(mouse), false, s, 15);
}
