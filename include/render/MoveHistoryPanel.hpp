#pragma once

#include <SFML/Graphics.hpp>
#include <cstddef>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "../app/AssetManager.hpp"
#include "BoardLayout.hpp"

class MoveHistoryPanel {
public:
    struct Hit {
        enum class Kind { None, Ply, Live };

        Kind kind = Kind::None;
        std::size_t ply = 0; // for Kind::Ply: number of moves to show (1-based)
    };

    explicit MoveHistoryPanel(AssetManager &assetManager);

    void setMoves(const std::vector<std::string> &moveText);

    // `reviewPly` is empty while the live game is shown.
    void drawPanel(
        sf::RenderWindow &window,
        const BoardLayout &layout,
        std::optional<std::size_t> reviewPly,
        sf::Vector2f mousePosition
    );

    // Mouse-wheel scrolling (SFML's delta: positive = up). Does nothing
    // unless the pointer is over the panel.
    void handleScroll(float wheelDelta, sf::Vector2f position, const BoardLayout &layout);

    // What is under `position`, using the rectangles from the last draw.
    Hit hitTest(sf::Vector2f position) const;

private:
    AssetManager &assets;
    std::vector<std::string> moves;

    float scrollOffset = 0.f;   // pixels scrolled down from the first row
    float maxScroll = 0.f;      // recomputed on every draw
    std::size_t lastShownPly = 0;

    std::vector<std::pair<sf::FloatRect, std::size_t>> plyRects;
    sf::FloatRect liveRect;
};
