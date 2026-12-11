#pragma once

#include <SFML/Graphics.hpp>
#include <optional>
#include <string>
#include <utility>
#include <vector>
#include "../app/AssetManager.hpp"
#include "../chess/chess.hpp"
#include "../core/Game.hpp"
#include "BoardLayout.hpp"
#include "Theme.hpp"


class BoardRenderer {
public:
    BoardRenderer(
        const Game &game,
        AssetManager &assetManager,
        const std::string &boardTheme = "white_green"
    );

    void drawBoard(
        sf::RenderWindow &window,
        const BoardLayout &layout,
        std::optional<chess::Square> selectedSquare = std::nullopt,
        const std::vector<chess::Square> &legalDestinations = {},
        const std::vector<chess::Square> &legalCaptures = {}
    );

    // Switches the square colours (see theme::boardColours for the names).
    void setTheme(const std::string &boardTheme);

private:
    void drawLabels(sf::RenderWindow &window, const BoardLayout &layout);

    const Game &game;
    AssetManager &assets;
    theme::BoardColours colours;

    sf::CircleShape DestinationDot;
    sf::CircleShape captureRing;
};
