#include "../../include/render/PieceRenderer.hpp"
#include "../../include/render/BoardRenderer.hpp"
#include "../../include/render/BoardConstants.hpp"
#include "../../include/render/PieceTextureKey.hpp"
#include "../../include/input/BoardCoords.hpp"
#include <algorithm>
#include <string>


namespace {
    constexpr float SIZE_MODIFIER = 0.88f;
}

PieceRenderer::PieceRenderer(
    const Game &game,
    AssetManager &assetManager
)
    : game(game),
      assets(assetManager) {
}

void PieceRenderer::drawPieceAt(sf::RenderTarget &window, const BoardLayout &layout,
                                const chess::Piece piece, const sf::Vector2f center) {
    if (piece == chess::Piece::NONE) {
        return;
    }

    const std::string textureKey = pieceTextureKey(piece);
    if (textureKey.empty()) {
        return;
    }

    sf::Texture &texture = assets.getTexture(textureKey);
    sf::Sprite sprite(texture);

    const sf::Vector2u textureSize = texture.getSize();
    if (textureSize.x > 0 && textureSize.y > 0) {
        sprite.setScale({
            (layout.squareSize * SIZE_MODIFIER) / static_cast<float>(textureSize.x),
            (layout.squareSize * SIZE_MODIFIER) / static_cast<float>(textureSize.y)
        });
        sprite.setOrigin({
            static_cast<float>(textureSize.x) / 2.0f,
            static_cast<float>(textureSize.y) / 2.0f
        });
    }

    sprite.setPosition(center);
    window.draw(sprite);
}

void PieceRenderer::drawPieces(sf::RenderTarget &window, const BoardLayout &layout,
                               const std::vector<chess::Square> &hidden) {
    const chess::Board &board = game.displayBoard();
    const float squareSize = layout.squareSize;

    for (int rank = 0; rank < BoardConstants::BOARD_SIZE; ++rank) {
        for (int file = 0; file < BoardConstants::BOARD_SIZE; ++file) {
            const chess::Square square{chess::File(file), chess::Rank(rank)};

            const chess::Piece piece = board.at(square);
            if (piece == chess::Piece::NONE) {
                continue;
            }
            if (std::find(hidden.begin(), hidden.end(), square) != hidden.end()) {
                continue;
            }

            const sf::Vector2f topLeft = BoardCoords::squareToScreen(square, layout);
            drawPieceAt(window, layout, piece,
                        {topLeft.x + squareSize / 2.0f, topLeft.y + squareSize / 2.0f});
        }
    }
}
