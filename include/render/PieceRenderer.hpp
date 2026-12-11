#pragma once

#include <SFML/Graphics.hpp>

#include "../app/AssetManager.hpp"
#include "../chess/chess.hpp"
#include "../core/Game.hpp"
#include "BoardLayout.hpp"

class PieceRenderer {
public:
    PieceRenderer(
        const Game &game,
        AssetManager &assetManager
    );

    void drawPieces(sf::RenderWindow &window, const BoardLayout &layout);

private:
    const Game &game;
    AssetManager &assets;
};
