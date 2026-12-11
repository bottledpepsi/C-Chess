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
        Resume,
        PlayFriend,
        Quit
    };

    explicit MenuScreen(AssetManager &assets);

    // Shows the "Resume Game" card. `detail` is its second line (for example
    // "24 moves  -  5+0"). When the save could not be read the card is
    // greyed out and `detail` says so.
    void setSave(bool exists, bool readable, const std::string &detail);

    // A one-line message under the title (cleared with an empty string).
    void setNotice(const std::string &notice);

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
    std::string notice_;

    void rebuild(bool hasSave, bool readable, const std::string &detail);

    sf::FloatRect cardRect(std::size_t index, sf::Vector2u windowSize) const;

    void moveFocus(int step);
};
