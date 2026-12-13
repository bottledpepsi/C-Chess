#pragma once

#include <SFML/Graphics.hpp>

#include <string>
#include <vector>

#include "../app/AssetManager.hpp"

// Preferences, laid out as cards like the Python game: board colours, arrow
// colour, sound (on/off switch and volume) and motion. Every change applies as soon as you
// make it.
class PreferencesScreen {
public:
    enum class Action {
        None,
        Back,
        ThemeChanged,
        ArrowThemeChanged,
        VolumeChanged,      // while the slider is being dragged
        VolumeCommitted,    // dropped, or changed with the keyboard: save it
        SoundToggled,
        MotionToggled
    };

    PreferencesScreen(AssetManager &assets, const std::string &currentTheme,
                      const std::string &currentArrowTheme, float volume,
                      bool soundEnabled, bool reducedMotion);

    Action handleClick(sf::Vector2f mouse, sf::Vector2u windowSize);

    Action handleKey(sf::Keyboard::Key key, bool shift);

    void draw(sf::RenderTarget &target, sf::Vector2f mouse, sf::Vector2u windowSize);

    const std::string &theme() const;

    const std::string &arrowTheme() const;

    // 0..1
    float volume() const;

    bool soundEnabled() const;

    bool reducedMotion() const;

    // Brings the slider in line with a volume changed elsewhere (the game menu).
    void setVolume(float volume);

    // Mouse movement and button release, for dragging the volume slider.
    Action handleMove(sf::Vector2f mouse, sf::Vector2u windowSize);

    Action handleRelease();

private:
    struct Choice {
        std::string key;
        std::string label;
    };

    // Focus order: the board swatches (0..3), the arrow swatches (4..8),
    // then these, then Back.
    static constexpr int FOCUS_ARROWS = 4;
    static constexpr int FOCUS_SOUND = 9;
    static constexpr int FOCUS_VOLUME = 10;
    static constexpr int FOCUS_MOTION = 11;
    static constexpr int FOCUS_BACK = 12;
    static constexpr int FOCUS_COUNT = 13;

    AssetManager &assets_;
    std::vector<Choice> choices_;
    std::vector<std::string> arrowChoices_;
    std::size_t selected_ = 0;
    std::size_t selectedArrow_ = 0;
    int focus_ = -1;
    float volume_ = 1.f;
    bool soundEnabled_ = true;
    bool reducedMotion_ = false;
    bool draggingVolume_ = false;

    sf::FloatRect cardRect(std::size_t index, sf::Vector2u windowSize) const;

    sf::FloatRect swatchRect(std::size_t index, sf::Vector2u windowSize) const;

    sf::FloatRect arrowSwatchRect(std::size_t index, sf::Vector2u windowSize) const;

    sf::FloatRect soundToggleRect(sf::Vector2u windowSize) const;

    sf::FloatRect motionToggleRect(sf::Vector2u windowSize) const;

    sf::FloatRect volumeTrack(sf::Vector2u windowSize) const;

    sf::FloatRect backRect(sf::Vector2u windowSize) const;
};
