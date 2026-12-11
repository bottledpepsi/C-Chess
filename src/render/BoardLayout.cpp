#include "../../include/render/BoardLayout.hpp"
#include "../../include/render/BoardConstants.hpp"

#include <algorithm>
#include <cmath>

BoardLayout BoardLayout::compute(const sf::Vector2u windowSize, const bool flipped) {
    BoardLayout layout;
    layout.flipped = flipped;

    const auto windowWidth = static_cast<float>(windowSize.x);
    const auto windowHeight = static_cast<float>(windowSize.y);

    const float scale = std::max(
        std::min(windowWidth / BoardConstants::DESIGN_WIDTH,
                 windowHeight / BoardConstants::DESIGN_HEIGHT),
        0.1f
    );
    layout.scale = scale;

    const float trayHeight = BoardConstants::TRAY_HEIGHT * scale;
    const float rankLabelWidth = BoardConstants::RANK_LABEL_WIDTH * scale;
    const float fileLabelHeight = BoardConstants::FILE_LABEL_HEIGHT * scale;
    const float panelWidth = BoardConstants::PANEL_WIDTH * scale;
    const float gap = BoardConstants::BOARD_PANEL_GAP * scale;

    // Everything left of the history panel (trays reach right up to it).
    const float leftAreaWidth = std::max(windowWidth - panelWidth, 1.f);
    layout.trayHeight = trayHeight;
    layout.trayWidth = leftAreaWidth;
    layout.topTrayPosition = {0.f, 0.f};
    layout.bottomTrayPosition = {0.f, std::max(windowHeight - trayHeight, trayHeight)};

    // Space for the board plus its rank-label gutter (left) and file-label
    // strip (below), between the trays.
    const float availableWidth = std::max(leftAreaWidth - gap - rankLabelWidth, 8.f);
    const float availableHeight =
            std::max(windowHeight - 2.f * trayHeight - fileLabelHeight, 8.f);

    // Whole pixels per square keeps the board crisp.
    const float squareSize =
            std::max(std::floor(std::min(availableWidth, availableHeight) / 8.f), 1.f);
    const float boardSize = squareSize * BoardConstants::BOARD_SIZE;

    layout.squareSize = squareSize;
    layout.boardSize = boardSize;

    // Centre the board together with its gutters.
    const float blockWidth = rankLabelWidth + boardSize;
    const float blockHeight = boardSize + fileLabelHeight;
    layout.boardOrigin = {
        std::floor((leftAreaWidth - gap - blockWidth) / 2.f + rankLabelWidth),
        std::floor(trayHeight + (windowHeight - 2.f * trayHeight - blockHeight) / 2.f)
    };

    layout.panelPosition = {windowWidth - panelWidth, 0.f};
    layout.panelWidth = panelWidth;
    layout.panelHeight = windowHeight;

    return layout;
}
