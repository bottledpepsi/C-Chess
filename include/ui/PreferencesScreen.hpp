#pragma once

#include <SFML/Graphics.hpp>

#include <string>
#include <vector>

#include "../app/AssetManager.hpp"

// Preferences: pick the board colours. Changes apply as soon as you click.
class PreferencesScreen {
public:
    enum class Action {
        None,
        Back,
        ThemeChanged
    };

    PreferencesScreen(AssetManager &assets, const std::string &currentTheme);

    Action handleClick(sf::Vector2f mouse, sf::Vector2u windowSize);

    Action handleKey(sf::Keyboard::Key key, bool shift);

    void draw(sf::RenderTarget &target, sf::Vector2f mouse, sf::Vector2u windowSize);

    const std::string &theme() const;

private:
    struct Choice {
        std::string key;
        std::string label;
    };

    AssetManager &assets_;
    std::vector<Choice> choices_;
    std::size_t selected_ = 0;
    int focus_ = -1;   // 0..choices-1 swatches, then Back

    sf::FloatRect swatchRect(std::size_t index, sf::Vector2u windowSize) const;

    sf::FloatRect backRect(sf::Vector2u windowSize) const;
};
