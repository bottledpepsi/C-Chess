#pragma once

#include <SFML/Graphics.hpp>
#include <vector>
#include "../app/AssetManager.hpp"
#include "../chess/chess.hpp"
#include "BoardLayout.hpp"

class TrayRenderer {
public:
    explicit TrayRenderer(AssetManager &assetManager);

    // `topOwner` is the colour whose tray is at the top of the screen. Each
    // list holds the pieces taken by that tray's owner; the owner who is
    // ahead on material also gets a "+N".
    void drawTrays(
        sf::RenderWindow &window,
        const BoardLayout &layout,
        chess::Color topOwner,
        const std::vector<chess::Piece> &topCaptured,
        const std::vector<chess::Piece> &bottomCaptured
    );

private:
    void drawTray(
        sf::RenderWindow &window,
        const BoardLayout &layout,
        sf::Vector2f position,
        chess::Color owner,
        const std::vector<chess::Piece> &captured,
        int lead
    );

    AssetManager &assets;
};
