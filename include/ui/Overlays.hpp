#pragma once

#include <SFML/Graphics.hpp>

#include <string>

#include "../app/AssetManager.hpp"
#include "../render/BoardLayout.hpp"

// Modal dialogs drawn over the game: a Yes/Cancel confirmation and the
// in-game menu.
class Overlays {
public:
    enum class ConfirmHit { None, Cancel, Confirm };
    enum class MenuHit { None, Resume, MainMenu };

    explicit Overlays(AssetManager &assets);

    void drawConfirm(sf::RenderTarget &target, sf::Vector2u windowSize, sf::Vector2f mouse,
                     const std::string &title, const std::string &message,
                     const std::string &cancelLabel, const std::string &confirmLabel);

    ConfirmHit hitConfirm(sf::Vector2f mouse, sf::Vector2u windowSize) const;

    void drawGameMenu(sf::RenderTarget &target, const BoardLayout &layout, sf::Vector2u windowSize,
                      sf::Vector2f mouse, const std::string &mainMenuLabel);

    MenuHit hitGameMenu(sf::Vector2f mouse, const BoardLayout &layout, sf::Vector2u windowSize) const;

private:
    AssetManager &assets_;

    sf::FloatRect confirmBox(sf::Vector2u windowSize) const;

    sf::FloatRect cancelButton(sf::Vector2u windowSize) const;

    sf::FloatRect confirmButton(sf::Vector2u windowSize) const;

    sf::FloatRect menuBox(const BoardLayout &layout, sf::Vector2u windowSize) const;

    sf::FloatRect menuButton(std::size_t index, const BoardLayout &layout, sf::Vector2u windowSize) const;
};
