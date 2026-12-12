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

sf::FloatRect Overlays::menuBox(const BoardLayout &layout, sf::Vector2u windowSize) const {
    const float s = ui::scaleFor(windowSize);
    const float w = 320.f * s, h = 300.f * s;
    const float cx = layout.panelPosition.x / 2.f;  // centred over the board, not the panel
    return sf::FloatRect({cx - w / 2.f, static_cast<float>(windowSize.y) / 2.f - h / 2.f}, {w, h});
}

sf::FloatRect Overlays::menuButton(std::size_t index, const BoardLayout &layout, sf::Vector2u windowSize) const {
    const float s = ui::scaleFor(windowSize);
    const sf::FloatRect box = menuBox(layout, windowSize);
    const float w = 250.f * s, h = 42.f * s, gap = 10.f * s;
    return sf::FloatRect({box.position.x + box.size.x / 2.f - w / 2.f,
                          box.position.y + 150.f * s + static_cast<float>(index) * (h + gap)}, {w, h});
}

sf::FloatRect Overlays::volumeTrack(const BoardLayout &layout, sf::Vector2u windowSize) const {
    const float s = ui::scaleFor(windowSize);
    const sf::FloatRect box = menuBox(layout, windowSize);
    const float w = 250.f * s;
    return sf::FloatRect({box.position.x + box.size.x / 2.f - w / 2.f, box.position.y + 114.f * s},
                         {w, 20.f * s});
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
    if (menuButton(1, layout, windowSize).contains(mouse)) return MenuHit::Resume;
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
               {cx, box.position.y + 34.f * s}, draw::Anchor::Center, true);
    draw::text(target, font, "What would you like to do?", draw::fontSize(13.f, s), sf::Color(150, 150, 150),
               {cx, box.position.y + 60.f * s}, draw::Anchor::Center);

    // Volume
    const sf::FloatRect track = volumeTrack(layout, windowSize);
    draw::text(target, font, "Volume", draw::fontSize(13.f, s), sf::Color(150, 150, 150),
               {track.position.x, track.position.y - 16.f * s}, draw::Anchor::MidLeft);
    draw::text(target, font, std::to_string(static_cast<int>(volume * 100.f + 0.5f)) + "%",
               draw::fontSize(13.f, s), sf::Color(220, 220, 220),
               {track.position.x + track.size.x, track.position.y - 16.f * s},
               draw::Anchor::MidRight, true);
    ui::drawSlider(target, track, volume, ui::sliderHit(track, mouse, s), draggingVolume, false, s);

    const sf::FloatRect first = menuButton(0, layout, windowSize);
    ui::drawButton(target, font, first, mainMenuLabel, sf::Color(65, 115, 65), true,
                   first.contains(mouse), false, s, 16);
    const sf::FloatRect second = menuButton(1, layout, windowSize);
    ui::drawButton(target, font, second, "Resume", sf::Color(70, 70, 80), true,
                   second.contains(mouse), false, s, 15);
}
