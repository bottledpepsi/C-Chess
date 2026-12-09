#pragma once

#include <SFML/Graphics.hpp>
#include <vector>
#include "../chess/chess.hpp"
#include "../app/AssetManager.hpp"
#include "BoardLayout.hpp"

class TrayRenderer {
public:
    static constexpr float TRAY_HEIGHT = 64.f;
    static constexpr sf::Color TRAY_COLOUR{52, 52, 52};
    float pixelScale = 1.0f;

    TrayRenderer(
        AssetManager &assetManager
    );

    // `topCaptured` / `bottomCaptured` are the pieces taken by the player who
    // owns that tray. The tray whose owner is ahead on material shows "+N".
    void drawTrays(
        sf::RenderWindow &window,
        const BoardLayout &layout,
        const std::vector<chess::Piece> &topCaptured,
        const std::vector<chess::Piece> &bottomCaptured
    );

private:
    void drawCaptured(
        sf::RenderWindow &window,
        const BoardLayout &layout,
        sf::Vector2f trayPosition,
        const std::vector<chess::Piece> &captured,
        int lead
    );

    AssetManager &assets;
    sf::RectangleShape tray;
    sf::Text label;
};
