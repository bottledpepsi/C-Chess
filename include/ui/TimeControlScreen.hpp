#pragma once

#include <SFML/Graphics.hpp>

#include <cstddef>

#include "../app/AssetManager.hpp"
#include "../core/TimeControl.hpp"

// "Choose a time control": a 3x2 grid of presets, Start Game and Back.
class TimeControlScreen {
public:
    enum class Action {
        None,
        Start,
        Back
    };

    explicit TimeControlScreen(AssetManager &assets);

    Action handleClick(sf::Vector2f mouse, sf::Vector2u windowSize);

    Action handleKey(sf::Keyboard::Key key, bool shift);

    void draw(sf::RenderTarget &target, sf::Vector2f mouse, sf::Vector2u windowSize);

    const TimeControl &selected() const;

    void select(const std::string &key);

private:
    AssetManager &assets_;
    std::size_t selected_ = 0;
    int focus_ = -1;  // 0..count-1 cards, then Start, then Back

    sf::FloatRect presetRect(std::size_t index, sf::Vector2u windowSize) const;

    sf::FloatRect startRect(sf::Vector2u windowSize) const;

    sf::FloatRect backRect(sf::Vector2u windowSize) const;

    int focusCount() const;
};
