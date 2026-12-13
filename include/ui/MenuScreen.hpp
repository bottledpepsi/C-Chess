#pragma once

#include <SFML/Graphics.hpp>

#include <string>
#include <vector>

#include "../app/AssetManager.hpp"

// The main menu: a title, a stack of main buttons, a row of smaller ones
// (Preferences, Quit) and a link to the website.
class MenuScreen {
public:
    enum class Action {
        None,
        Resume,
        PlayFriend,
        Preferences,
        Quit,
        OpenWebsite
    };

    explicit MenuScreen(AssetManager &assets);

    // Shows the "Resume Game" card. `detail` is its second line (for example
    // "24 moves  -  5+0"). When the save could not be read the card is
    // greyed out and `detail` says so.
    void setSave(bool exists, bool readable, const std::string &detail);

    // A one-line message under the title (cleared with an empty string).
    void setNotice(const std::string &notice);

    // The link at the bottom. An empty string hides it.
    void setWebsite(const std::string &url);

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
        bool secondary;  // drawn in the small row under the main stack
    };

    // Where everything sits for one window size.
    struct Layout {
        sf::Vector2f title;      // centre of the title line
        sf::FloatRect bar;       // the short accent bar under the title
        sf::Vector2f subtitle;
        sf::Vector2f notice;
        std::vector<sf::FloatRect> rects;  // one per item
    };

    AssetManager &assets_;
    std::vector<Item> items_;
    int focus_ = -1;
    std::string notice_;
    std::string websiteUrl_;

    void rebuild(bool hasSave, bool readable, const std::string &detail);

    Layout layout(sf::Vector2u windowSize) const;

    // The first enabled main button gets the green emphasis.
    int primaryIndex() const;

    sf::FloatRect linkRect(sf::Vector2u windowSize) const;

    std::string linkText() const;

    void moveFocus(int step);
};
