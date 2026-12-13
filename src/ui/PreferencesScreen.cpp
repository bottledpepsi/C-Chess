#include "../../include/ui/PreferencesScreen.hpp"

#include "../../include/render/Draw.hpp"
#include "../../include/render/Theme.hpp"
#include "../../include/ui/Slider.hpp"
#include "../../include/ui/Widgets.hpp"

#include <algorithm>
#include <string>

// Layout in design pixels. Three cards, 560 wide, centred.
namespace {
    constexpr float CARD_W = 560.f;
    constexpr float CARD_TOPS[3] = {120.f, 268.f, 426.f};
    constexpr float CARD_HEIGHTS[3] = {140.f, 150.f, 96.f};

    constexpr float PILL_W = 64.f;
    constexpr float PILL_H = 30.f;
    constexpr float SWATCH_W = 110.f;
    constexpr float SWATCH_H = 56.f;
    constexpr float SWATCH_GAP = 12.f;

    constexpr float PAD = 20.f;   // card edge to its text
}

PreferencesScreen::PreferencesScreen(AssetManager &assets, const std::string &currentTheme, float volume,
                                     bool soundEnabled, bool reducedMotion)
    : assets_(assets), volume_(std::clamp(volume, 0.f, 1.f)),
      soundEnabled_(soundEnabled), reducedMotion_(reducedMotion) {
    choices_ = {
        {"white_green", "Green"},
        {"white_blue", "Blue"},
        {"white_red", "Red"},
        {"colorblind_safe", "Colourblind"},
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

float PreferencesScreen::volume() const {
    return volume_;
}

bool PreferencesScreen::soundEnabled() const {
    return soundEnabled_;
}

bool PreferencesScreen::reducedMotion() const {
    return reducedMotion_;
}

void PreferencesScreen::setVolume(float volume) {
    volume_ = std::clamp(volume, 0.f, 1.f);
    draggingVolume_ = false;
}

sf::FloatRect PreferencesScreen::cardRect(std::size_t index, sf::Vector2u windowSize) const {
    const float scale = ui::scaleFor(windowSize);
    const float w = CARD_W * scale;
    return sf::FloatRect({static_cast<float>(windowSize.x) / 2.f - w / 2.f, CARD_TOPS[index] * scale},
                         {w, CARD_HEIGHTS[index] * scale});
}

sf::FloatRect PreferencesScreen::swatchRect(std::size_t index, sf::Vector2u windowSize) const {
    const float scale = ui::scaleFor(windowSize);
    const sf::FloatRect card = cardRect(0, windowSize);
    const float count = static_cast<float>(choices_.size());
    const float rowW = count * SWATCH_W + (count - 1.f) * SWATCH_GAP;
    const float x0 = card.position.x + card.size.x / 2.f - rowW / 2.f * scale;
    return sf::FloatRect({x0 + static_cast<float>(index) * (SWATCH_W + SWATCH_GAP) * scale,
                          card.position.y + 60.f * scale},
                         {SWATCH_W * scale, SWATCH_H * scale});
}

sf::FloatRect PreferencesScreen::soundToggleRect(sf::Vector2u windowSize) const {
    const float scale = ui::scaleFor(windowSize);
    const sf::FloatRect card = cardRect(1, windowSize);
    return sf::FloatRect({card.position.x + card.size.x - (PAD + PILL_W) * scale,
                          card.position.y + 52.f * scale}, {PILL_W * scale, PILL_H * scale});
}

sf::FloatRect PreferencesScreen::motionToggleRect(sf::Vector2u windowSize) const {
    const float scale = ui::scaleFor(windowSize);
    const sf::FloatRect card = cardRect(2, windowSize);
    return sf::FloatRect({card.position.x + card.size.x - (PAD + PILL_W) * scale,
                          card.position.y + 52.f * scale}, {PILL_W * scale, PILL_H * scale});
}

sf::FloatRect PreferencesScreen::volumeTrack(sf::Vector2u windowSize) const {
    const float scale = ui::scaleFor(windowSize);
    const sf::FloatRect card = cardRect(1, windowSize);
    return sf::FloatRect({card.position.x + (PAD + 4.f) * scale, card.position.y + 118.f * scale},
                         {card.size.x - 2.f * (PAD + 4.f) * scale, 20.f * scale});
}

sf::FloatRect PreferencesScreen::backRect(sf::Vector2u windowSize) const {
    const float scale = ui::scaleFor(windowSize);
    return sf::FloatRect({12.f * scale, 12.f * scale}, {90.f * scale, 36.f * scale});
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

PreferencesScreen::Action PreferencesScreen::handleClick(sf::Vector2f mouse, sf::Vector2u windowSize) {
    if (backRect(windowSize).contains(mouse)) {
        return Action::Back;
    }
    if (ui::sliderHit(volumeTrack(windowSize), mouse, ui::scaleFor(windowSize))) {
        draggingVolume_ = true;
        volume_ = ui::sliderValue(volumeTrack(windowSize), mouse.x);
        return Action::VolumeChanged;
    }
    if (soundToggleRect(windowSize).contains(mouse)) {
        soundEnabled_ = !soundEnabled_;
        return Action::SoundToggled;
    }
    if (motionToggleRect(windowSize).contains(mouse)) {
        reducedMotion_ = !reducedMotion_;
        return Action::MotionToggled;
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
    switch (key) {
        case sf::Keyboard::Key::Escape:
            draggingVolume_ = false;
            return Action::Back;
        case sf::Keyboard::Key::Tab:
            focus_ = (focus_ + (shift ? -1 : 1) + FOCUS_COUNT) % FOCUS_COUNT;
            break;
        case sf::Keyboard::Key::Down:
            if (focus_ < 0) {
                focus_ = static_cast<int>(selected_);
            } else if (focus_ < swatches) {
                focus_ = FOCUS_SOUND;   // leave the row of swatches
            } else {
                focus_ = std::min(focus_ + 1, FOCUS_BACK);
            }
            break;
        case sf::Keyboard::Key::Up:
            if (focus_ == FOCUS_SOUND) {
                focus_ = static_cast<int>(selected_);
            } else if (focus_ > FOCUS_SOUND) {
                --focus_;
            }
            break;
        case sf::Keyboard::Key::Right:
            if (focus_ == FOCUS_VOLUME) {
                volume_ = std::min(1.f, volume_ + 0.05f);
                return Action::VolumeCommitted;
            }
            if (focus_ >= 0 && focus_ < swatches - 1) ++focus_;
            break;
        case sf::Keyboard::Key::Left:
            if (focus_ == FOCUS_VOLUME) {
                volume_ = std::max(0.f, volume_ - 0.05f);
                return Action::VolumeCommitted;
            }
            if (focus_ > 0 && focus_ < swatches) --focus_;
            break;
        case sf::Keyboard::Key::Enter:
        case sf::Keyboard::Key::Space:
            if (focus_ == FOCUS_BACK) {
                return Action::Back;
            }
            if (focus_ == FOCUS_SOUND) {
                soundEnabled_ = !soundEnabled_;
                return Action::SoundToggled;
            }
            if (focus_ == FOCUS_MOTION) {
                reducedMotion_ = !reducedMotion_;
                return Action::MotionToggled;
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

namespace {
    // A switch: green track with the knob on the right when on.
    void drawPill(sf::RenderTarget &target, const sf::FloatRect &rect, bool on, bool hovered,
                  bool focused, float scale) {
        const sf::Color track = on ? theme::MENU_ACCENT_BRIGHT
                                   : (hovered ? sf::Color(70, 70, 76) : sf::Color(50, 50, 56));
        draw::roundedRect(target, rect, rect.size.y / 2.f, track);

        const float r = rect.size.y / 2.f - 4.f * scale;
        const float cx = on ? rect.position.x + rect.size.x - r - 4.f * scale
                            : rect.position.x + r + 4.f * scale;
        sf::CircleShape knob(r, 32);
        knob.setOrigin({r, r});
        knob.setPosition({cx, rect.position.y + rect.size.y / 2.f});
        knob.setFillColor(sf::Color(235, 235, 235));
        target.draw(knob);

        if (focused) {
            ui::drawFocusRing(target, rect, rect.size.y / 2.f, scale);
        }
    }

    // The heading and one-line description at the top of a card.
    void drawCardHeader(sf::RenderTarget &target, const sf::Font &font, const sf::FloatRect &card,
                        const std::string &heading, const std::string &description, float scale) {
        draw::roundedRect(target, card, 12.f * scale, sf::Color(26, 26, 30), sf::Color(52, 52, 58), 1.f * scale);
        draw::text(target, font, heading, draw::fontSize(17.f, scale), theme::MENU_TEXT,
                   {card.position.x + PAD * scale, card.position.y + 14.f * scale},
                   draw::Anchor::TopLeft, true);
        draw::text(target, font, description, draw::fontSize(13.f, scale), theme::MENU_TEXT_SUB,
                   {card.position.x + PAD * scale, card.position.y + 37.f * scale},
                   draw::Anchor::TopLeft);
    }

    // "Label ........ On [switch]" on one row.
    void drawSwitchRow(sf::RenderTarget &target, const sf::Font &font, const sf::FloatRect &card,
                       const sf::FloatRect &pill, const std::string &label, bool on, float scale) {
        const float y = pill.position.y + pill.size.y / 2.f;
        draw::text(target, font, label, draw::fontSize(14.f, scale), theme::MENU_TEXT,
                   {card.position.x + PAD * scale, y}, draw::Anchor::MidLeft);
        draw::text(target, font, on ? "On" : "Off", draw::fontSize(14.f, scale),
                   on ? theme::MENU_TEXT : theme::MENU_TEXT_SUB,
                   {pill.position.x - 12.f * scale, y}, draw::Anchor::MidRight, true);
    }
}

void PreferencesScreen::draw(sf::RenderTarget &target, sf::Vector2f mouse, sf::Vector2u windowSize) {
    const sf::Font &font = assets_.getFont("DejaVuSans");
    const float scale = ui::scaleFor(windowSize);
    const float cx = static_cast<float>(windowSize.x) / 2.f;

    draw::text(target, font, "Preferences", draw::fontSize(24.f, scale), theme::MENU_TEXT,
               {cx, 56.f * scale}, draw::Anchor::Center, true);
    draw::text(target, font, "Customise the look and feel of your board", draw::fontSize(14.f, scale),
               theme::MENU_TEXT_SUB, {cx, 86.f * scale}, draw::Anchor::Center);

    // ---- Board theme -----------------------------------------------------
    const sf::FloatRect boardCard = cardRect(0, windowSize);
    drawCardHeader(target, font, boardCard, "Board Theme", "Choose the colour scheme for the squares.", scale);
    for (std::size_t i = 0; i < choices_.size(); ++i) {
        const sf::FloatRect rect = swatchRect(i, windowSize);
        const bool isSelected = i == selected_;
        const bool hovered = rect.contains(mouse);

        draw::roundedRect(target, rect, 10.f * scale, sf::Color(30, 30, 34),
                          isSelected ? theme::MENU_ACCENT_BRIGHT
                                     : (hovered ? sf::Color(90, 90, 96) : sf::Color(60, 60, 66)),
                          (isSelected ? 3.f : 2.f) * scale);

        // A 4x2 sample of the board colours.
        const theme::BoardColours colours = theme::boardColours(choices_[i].key);
        const float cell = 18.f * scale;
        const float sx = rect.position.x + rect.size.x / 2.f - 2.f * cell;
        const float sy = rect.position.y + rect.size.y / 2.f - cell;
        for (int r = 0; r < 2; ++r) {
            for (int c = 0; c < 4; ++c) {
                sf::RectangleShape square({cell, cell});
                square.setPosition({sx + static_cast<float>(c) * cell, sy + static_cast<float>(r) * cell});
                square.setFillColor((r + c) % 2 == 0 ? colours.light : colours.dark);
                target.draw(square);
            }
        }
        draw::text(target, font, choices_[i].label, draw::fontSize(12.f, scale),
                   isSelected ? theme::MENU_TEXT : theme::MENU_TEXT_SUB,
                   {rect.position.x + rect.size.x / 2.f, rect.position.y + rect.size.y + 14.f * scale},
                   draw::Anchor::Center);
        if (focus_ == static_cast<int>(i)) {
            ui::drawFocusRing(target, rect, 10.f, scale);
        }
    }

    // ---- Sound -----------------------------------------------------------
    const sf::FloatRect soundCard = cardRect(1, windowSize);
    drawCardHeader(target, font, soundCard, "Sound", "Turn sound effects on or off and set the volume.", scale);
    const sf::FloatRect soundPill = soundToggleRect(windowSize);
    drawSwitchRow(target, font, soundCard, soundPill, "Sound Effects", soundEnabled_, scale);
    drawPill(target, soundPill, soundEnabled_, soundPill.contains(mouse), focus_ == FOCUS_SOUND, scale);

    const sf::FloatRect track = volumeTrack(windowSize);
    const float labelY = track.position.y - 16.f * scale;
    draw::text(target, font, "Volume", draw::fontSize(14.f, scale), theme::MENU_TEXT,
               {soundCard.position.x + PAD * scale, labelY}, draw::Anchor::MidLeft);
    draw::text(target, font, std::to_string(static_cast<int>(volume_ * 100.f + 0.5f)) + "%",
               draw::fontSize(14.f, scale), theme::MENU_TEXT,
               {soundCard.position.x + soundCard.size.x - PAD * scale, labelY},
               draw::Anchor::MidRight, true);
    ui::drawSlider(target, track, volume_, ui::sliderHit(track, mouse, scale), draggingVolume_,
                   focus_ == FOCUS_VOLUME, scale);

    // ---- Motion ----------------------------------------------------------
    const sf::FloatRect motionCard = cardRect(2, windowSize);
    drawCardHeader(target, font, motionCard, "Motion", "Skip piece slides and the board turn.", scale);
    const sf::FloatRect motionPill = motionToggleRect(windowSize);
    drawSwitchRow(target, font, motionCard, motionPill, "Reduced Motion", reducedMotion_, scale);
    drawPill(target, motionPill, reducedMotion_, motionPill.contains(mouse), focus_ == FOCUS_MOTION, scale);

    // ---- Back ------------------------------------------------------------
    const sf::FloatRect back = backRect(windowSize);
    draw::text(target, font, "< Back", draw::fontSize(14.f, scale),
               back.contains(mouse) ? theme::MENU_TEXT : theme::MENU_TEXT_SUB,
               {back.position.x + 6.f * scale, back.position.y + back.size.y / 2.f},
               draw::Anchor::MidLeft, true);
    if (focus_ == FOCUS_BACK) {
        ui::drawFocusRing(target, back, 8.f, scale);
    }
}
