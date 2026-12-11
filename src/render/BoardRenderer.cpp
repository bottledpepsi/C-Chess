#include "../../include/render/BoardRenderer.hpp"
#include "../../include/render/BoardConstants.hpp"
#include "../../include/render/Draw.hpp"
#include "../../include/input/BoardCoords.hpp"

#include <algorithm>
#include <string>

BoardRenderer::BoardRenderer(
    const Game &game,
    AssetManager &assetManager,
    const std::string &boardTheme
)
    : game(game),
      assets(assetManager),
      colours(theme::boardColours(boardTheme)),
      DestinationDot(1.f),
      captureRing(1.f) {
    DestinationDot.setFillColor(sf::Color(0, 0, 0, 80));
    captureRing.setFillColor(sf::Color::Transparent);
    captureRing.setOutlineColor(sf::Color(0, 0, 0, 85));
}

void BoardRenderer::drawBoard(
    sf::RenderWindow &window,
    const BoardLayout &layout,
    const std::optional<chess::Square> selectedSquare,
    const std::vector<chess::Square> &legalDestinations,
    const std::vector<chess::Square> &legalCaptures
) {
    const chess::Board &board = game.displayBoard();
    const float squareSize = layout.squareSize;
    const float unit = squareSize / BoardConstants::REFERENCE_SQUARE_SIZE;

    sf::RectangleShape square({squareSize, squareSize});

    // Indicator sizes follow the Python version (at 75 px squares: dot radius
    // 12, ring radius 33 and 6 px thick).
    const float dotRadius = 12.f * unit;
    DestinationDot.setRadius(dotRadius);
    DestinationDot.setOrigin({dotRadius, dotRadius});

    const float ringRadius = squareSize / 2.f - 4.f * unit;
    captureRing.setRadius(ringRadius);
    captureRing.setOutlineThickness(-6.f * unit);
    captureRing.setOrigin({ringRadius, ringRadius});

    // Only the king of the side to move can be in check.
    std::optional<chess::Square> checkSquare;
    if (board.inCheck()) {
        checkSquare = board.kingSq(board.sideToMove());
    }

    const auto lastMove = game.displayedLastMove();

    for (int rank = 0; rank < BoardConstants::BOARD_SIZE; ++rank) {
        for (int file = 0; file < BoardConstants::BOARD_SIZE; ++file) {
            const chess::Square sq{chess::File(file), chess::Rank(rank)};
            const bool isLight = (file + rank) % 2 == 1;

            sf::Color colour = isLight ? colours.light : colours.dark;
            if (checkSquare.has_value() && sq == *checkSquare) {
                colour = isLight ? theme::SQ_CHECK_LIGHT : theme::SQ_CHECK_DARK;
            } else if (selectedSquare.has_value() && sq == *selectedSquare) {
                colour = isLight ? theme::SQ_SELECTED_LIGHT : theme::SQ_SELECTED_DARK;
            } else if (lastMove.has_value() && (sq == lastMove->first || sq == lastMove->second)) {
                colour = isLight ? theme::SQ_LAST_LIGHT : theme::SQ_LAST_DARK;
            }

            square.setFillColor(colour);
            square.setPosition(BoardCoords::squareToScreen(sq, layout));
            window.draw(square);
        }
    }

    // Indicators go on top of every square so a neighbour's fill never covers them.
    const auto isCapture = [&](const chess::Square sq) {
        return std::find(legalCaptures.begin(), legalCaptures.end(), sq) != legalCaptures.end();
    };

    for (const chess::Square &destination: legalDestinations) {
        const sf::Vector2f topLeft = BoardCoords::squareToScreen(destination, layout);
        const sf::Vector2f centre{topLeft.x + squareSize / 2.f, topLeft.y + squareSize / 2.f};

        if (isCapture(destination)) {
            captureRing.setPosition(centre);
            window.draw(captureRing);
        } else {
            DestinationDot.setPosition(centre);
            window.draw(DestinationDot);
        }
    }

    drawLabels(window, layout);
}

void BoardRenderer::drawLabels(sf::RenderWindow &window, const BoardLayout &layout) {
    const sf::Font &font = assets.getFont("DejaVuSans");
    const unsigned int size = draw::fontSize(13.f, layout.scale);

    for (int row = 0; row < BoardConstants::BOARD_SIZE; ++row) {
        const std::string rank = std::to_string(layout.flipped ? row + 1 : 8 - row);
        draw::text(
            window, font, rank, size, theme::LABEL,
            {
                layout.boardOrigin.x - 4.f * layout.scale,
                layout.boardOrigin.y + (static_cast<float>(row) + 0.5f) * layout.squareSize
            },
            draw::Anchor::MidRight, true
        );
    }

    for (int column = 0; column < BoardConstants::BOARD_SIZE; ++column) {
        const char letter = static_cast<char>(layout.flipped ? 'h' - column : 'a' + column);
        draw::text(
            window, font, std::string(1, letter), size, theme::LABEL,
            {
                layout.boardOrigin.x + (static_cast<float>(column) + 0.5f) * layout.squareSize,
                layout.boardOrigin.y + layout.boardSize + 5.f * layout.scale
            },
            draw::Anchor::TopCenter, true
        );
    }
}

void BoardRenderer::setTheme(const std::string &boardTheme) {
    colours = theme::boardColours(boardTheme);
}
