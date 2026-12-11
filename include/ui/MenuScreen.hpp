#pragma once

#include <SFML/Graphics.hpp>

#include <string>
#include <vector>

#include "../app/AssetManager.hpp"

// The main menu: a title and a column of cards.
class MenuScreen {
public:
    enum class Action {
        None,
        PlayFriend,
        Quit
    };

    explicit MenuScreen(AssetManager &assets);

    // Mouse position is in view coordinates.
    Action handleClick(sf::Vector2f mouse, sf::Vector2u windowSize);

    Action handleKey(sf::Keyboard::Key key, bool shift);

    void draw(sf::RenderTarget &target, sf::Vector2f mouse, sf::Vector2u windowSize);

private:
    struct Item {
        Action action;
        std::string label;
        std::string sublabel;
        bool enabled;
    };

    AssetManager &assets_;
    std::vector<Item> items_;
    int focus_ = -1;

    sf::FloatRect cardRect(std::size_t index, sf::Vector2u windowSize) const;

    void moveFocus(int step);
};
