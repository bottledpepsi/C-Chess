#include "../../include/render/TrayRenderer.hpp"
#include "../../include/render/PieceTextureKey.hpp"

#include <algorithm>
#include <string>

namespace {
    int pieceValue(const chess::Piece piece) {
        switch (piece.type().internal()) {
            case chess::PieceType::underlying::PAWN: return 1;
            case chess::PieceType::underlying::KNIGHT: return 3;
            case chess::PieceType::underlying::BISHOP: return 3;
            case chess::PieceType::underlying::ROOK: return 5;
            case chess::PieceType::underlying::QUEEN: return 9;
            default: return 0;
        }
    }

    int totalValue(const std::vector<chess::Piece> &pieces) {
        int total = 0;
        for (const chess::Piece &piece: pieces) {
            total += pieceValue(piece);
        }
        return total;
    }
}


TrayRenderer::TrayRenderer(
    AssetManager &assetManager
)
    : assets(assetManager),
      label(assets.getFont("DejaVuSans")) {
    tray.setSize({0.f, TrayRenderer::TRAY_HEIGHT});
    tray.setFillColor(TrayRenderer::TRAY_COLOUR);
}

void TrayRenderer::drawTrays(
    sf::RenderWindow &window,
    const BoardLayout &layout,
    const std::vector<chess::Piece> &topCaptured,
    const std::vector<chess::Piece> &bottomCaptured
) {
    const unsigned int scaledCharacterSize =
            AssetManager::sharpCharacterSize(16, pixelScale);

    label.setCharacterSize(scaledCharacterSize);

    if (pixelScale > 0.f) {
        const float textScale = 1.f / pixelScale;
        label.setScale({textScale, textScale});

        // Trays stay fixed-height and pinned to the top/bottom edges,
        // stretching only horizontally to match the current window width.
        tray.setSize({layout.trayWidth, layout.trayHeight});

        tray.setPosition(layout.topTrayPosition);
        window.draw(tray);

        tray.setPosition(layout.bottomTrayPosition);
        window.draw(tray);

        const int topLead = totalValue(topCaptured) - totalValue(bottomCaptured);
        drawCaptured(window, layout, layout.topTrayPosition, topCaptured, topLead);
        drawCaptured(window, layout, layout.bottomTrayPosition, bottomCaptured, -topLead);
    }
}

void TrayRenderer::drawCaptured(
    sf::RenderWindow &window,
    const BoardLayout &layout,
    const sf::Vector2f trayPosition,
    const std::vector<chess::Piece> &captured,
    const int lead
) {
    // Most valuable first, so the tray reads like a material summary.
    std::vector<chess::Piece> sorted = captured;
    std::stable_sort(sorted.begin(), sorted.end(),
        [](const chess::Piece a, const chess::Piece b) {
            return pieceValue(a) > pieceValue(b);
        });

    const float iconSize = layout.trayHeight * 0.6f;
    const float step = iconSize * 0.55f;   // icons overlap a little
    const float y = trayPosition.y + (layout.trayHeight - iconSize) / 2.f;
    float x = layout.boardOrigin.x;

    for (const chess::Piece &piece: sorted) {
        const std::string key = pieceTextureKey(piece);
        if (key.empty()) {
            continue;
        }

        sf::Texture &texture = assets.getTexture(key);
        const sf::Vector2u size = texture.getSize();
        if (size.x == 0 || size.y == 0) {
            continue;
        }

        sf::Sprite sprite(texture);
        sprite.setScale({iconSize / static_cast<float>(size.x), iconSize / static_cast<float>(size.y)});
        sprite.setPosition({x, y});
        window.draw(sprite);

        x += step;
    }

    if (lead > 0) {
        label.setString("+" + std::to_string(lead));
        label.setFillColor(sf::Color(200, 200, 200));
        const sf::FloatRect bounds = label.getLocalBounds();
        const float scale = label.getScale().x;
        label.setPosition({
            x + iconSize * 0.6f,
            trayPosition.y + (layout.trayHeight - bounds.size.y * scale) / 2.f - bounds.position.y * scale
        });
        window.draw(label);
    }
}
