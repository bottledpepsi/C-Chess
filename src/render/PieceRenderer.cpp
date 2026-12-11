#include "../../include/render/PieceRenderer.hpp"
#include "../../include/render/BoardRenderer.hpp"
#include "../../include/render/BoardConstants.hpp"
#include "../../include/render/PieceTextureKey.hpp"
#include "../../include/input/BoardCoords.hpp"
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

void PieceRenderer::drawPieces(sf::RenderWindow &window, const BoardLayout &layout) {
    const chess::Board &board = game.displayBoard();
    const float squareSize = layout.squareSize;

    for (int screenRank = 0; screenRank < BoardConstants::BOARD_SIZE; ++screenRank) {
        for (int screenFile = 0; screenFile < BoardConstants::BOARD_SIZE; ++screenFile) {
            const int boardFile = layout.flipped
                                      ? BoardConstants::BOARD_SIZE - 1 - screenFile
                                      : screenFile;
            const int boardRank = layout.flipped
                                      ? screenRank
                                      : BoardConstants::BOARD_SIZE - 1 - screenRank;

            const chess::Square square{
                chess::File(boardFile),
                chess::Rank(boardRank)
            };

            const chess::Piece piece = board.at(square);

            if (piece == chess::Piece::NONE) {
                continue;
            }

            const std::string textureKey = pieceTextureKey(piece);
            if (textureKey.empty()) {
                continue;
            }

            sf::Texture &texture = assets.getTexture(textureKey);
            sf::Sprite sprite(texture);

            const sf::Vector2u textureSize = texture.getSize();

            if (textureSize.x > 0 && textureSize.y > 0) {
                sprite.setScale({
                    (squareSize * SIZE_MODIFIER) /
                    static_cast<float>(textureSize.x),
                    (squareSize * SIZE_MODIFIER) /
                    static_cast<float>(textureSize.y)
                });

                sprite.setOrigin({
                    static_cast<float>(textureSize.x) / 2.0f,
                    static_cast<float>(textureSize.y) / 2.0f
                });
            }

            const sf::Vector2f topLeft = BoardCoords::squareToScreen(square, layout);

            sprite.setPosition({
                topLeft.x + squareSize / 2.0f,
                topLeft.y + squareSize / 2.0f
            });

            window.draw(sprite);
        }
    }
}
