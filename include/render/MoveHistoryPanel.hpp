#pragma once

#include <SFML/Graphics.hpp>
#include <string>
#include <vector>

#include "../app/AssetManager.hpp"
#include "BoardLayout.hpp"

class MoveHistoryPanel {
public:
    static constexpr float PANEL_WIDTH = 300.f;
    static constexpr sf::Color PANEL_COLOUR{38, 38, 38};
    static constexpr sf::Color ROW_ALT_COLOUR{46, 46, 46};
    static constexpr sf::Color TEXT_COLOUR{230, 230, 230};
    static constexpr float ROW_HEIGHT = 28.f;
    static constexpr float PADDING = 12.f;

    float pixelScale = 1.0f;

    explicit MoveHistoryPanel(AssetManager &assetManager);

    void addMove(const std::string &moveText);

    void clear();

    // Mouse-wheel scrolling. `wheelDelta` is SFML's value (positive = up).
    // Does nothing unless `boardLocalPos` is over the panel.
    void handleScroll(float wheelDelta, sf::Vector2f boardLocalPos, const BoardLayout &layout);

    void drawPanel(
        sf::RenderWindow &window,
        const BoardLayout &layout
    );

private:
    AssetManager &assets;
    sf::RectangleShape background;
    sf::RectangleShape rowHighlight;
    sf::Text label;
    std::vector<std::string> moves;

    // Index of the first row (a white + black move pair) that is visible.
    std::size_t scrollRow = 0;
    // Furthest the panel can scroll; recomputed on every draw.
    std::size_t maxScrollRow = 0;
    // True while the view sits at the bottom, so new moves stay in view.
    bool followLatest = true;
};
