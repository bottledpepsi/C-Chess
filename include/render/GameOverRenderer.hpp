#pragma once

#include <SFML/Graphics.hpp>

#include "../app/AssetManager.hpp"
#include "../core/Game.hpp"
#include "BoardLayout.hpp"

// The dimmed "White Wins!" screen with Rematch / Review / Main Menu.
class GameOverRenderer {
public:
    enum class Action { None, Rematch, Review, MainMenu };

    GameOverRenderer(AssetManager &assetManager, const Game &game);

    // True while the overlay is on screen (game over and not dismissed).
    bool visible() const;

    // Hides the overlay so the finished game can be reviewed.
    void dismiss();

    // Call when a new game starts so the overlay shows again at its end.
    void reset();

    void drawGameOver(sf::RenderWindow &window, const BoardLayout &layout, sf::Vector2f mouse);

    Action hitTest(sf::Vector2f mouse, const BoardLayout &layout) const;

    // "White Wins!" / "Black Wins!" / "Draw" and the reason below it.
    static std::string headline(const Game &game);

    static std::string subtitle(const Game &game);

private:
    AssetManager &assets;
    const Game &game_;
    bool dismissed_ = false;

    sf::FloatRect rematchRect(const BoardLayout &layout) const;

    sf::FloatRect reviewRect(const BoardLayout &layout) const;

    sf::FloatRect menuRect(const BoardLayout &layout) const;
};
