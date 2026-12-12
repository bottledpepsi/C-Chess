#pragma once

#include <SFML/Graphics.hpp>

#include <vector>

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

    // Draws every piece except those on `hidden` squares (a piece that is
    // being dragged or is sliding into place is drawn separately).
    void drawPieces(sf::RenderTarget &window, const BoardLayout &layout,
                    const std::vector<chess::Square> &hidden = {});

    // Draws one piece centred on `center` (screen pixels), at board size.
    void drawPieceAt(sf::RenderTarget &window, const BoardLayout &layout,
                     chess::Piece piece, sf::Vector2f center);

private:
    const Game &game;
    AssetManager &assets;
};
