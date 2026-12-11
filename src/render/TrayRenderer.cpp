#include "../../include/render/TrayRenderer.hpp"
#include "../../include/render/Draw.hpp"
#include "../../include/render/PieceTextureKey.hpp"
#include "../../include/render/Theme.hpp"

#include <algorithm>
#include <array>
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

    struct Group {
        chess::Piece piece;
        int count;
    };

    // Queen, rook, bishop, knight, pawn - each shown once with a count.
    std::vector<Group> groupByType(const std::vector<chess::Piece> &pieces) {
        std::vector<Group> groups;
        for (const chess::Piece &piece: pieces) {
            const auto found = std::find_if(groups.begin(), groups.end(), [&](const Group &g) {
                return g.piece == piece;
            });
            if (found != groups.end()) {
                ++found->count;
            } else {
                groups.push_back({piece, 1});
            }
        }
        std::stable_sort(groups.begin(), groups.end(), [](const Group &a, const Group &b) {
            return pieceValue(a.piece) > pieceValue(b.piece);
        });
        return groups;
    }
}

TrayRenderer::TrayRenderer(AssetManager &assetManager)
    : assets(assetManager) {
}

void TrayRenderer::drawTrays(
    sf::RenderWindow &window,
    const BoardLayout &layout,
    const chess::Color topOwner,
    const std::vector<chess::Piece> &topCaptured,
    const std::vector<chess::Piece> &bottomCaptured
) {
    const int topLead = totalValue(topCaptured) - totalValue(bottomCaptured);

    drawTray(window, layout, layout.topTrayPosition, topOwner, topCaptured, std::max(0, topLead));
    drawTray(window, layout, layout.bottomTrayPosition, ~topOwner, bottomCaptured, std::max(0, -topLead));
}

void TrayRenderer::drawTray(
    sf::RenderWindow &window,
    const BoardLayout &layout,
    const sf::Vector2f position,
    const chess::Color owner,
    const std::vector<chess::Piece> &captured,
    const int lead
) {
    const sf::Font &font = assets.getFont("DejaVuSans");
    const float scale = layout.scale;

    sf::RectangleShape background({layout.trayWidth, layout.trayHeight});
    background.setPosition(position);
    background.setFillColor(theme::TRAY_BG);
    window.draw(background);

    sf::RectangleShape topLine({layout.trayWidth, std::max(1.f, scale)});
    topLine.setPosition(position);
    topLine.setFillColor(theme::TRAY_BORDER);
    window.draw(topLine);

    const std::string label = std::string(owner == chess::Color::WHITE ? "White" : "Black") +
                              "'s captures";
    draw::text(window, font, label, draw::fontSize(13.f, scale), theme::LABEL,
               {position.x + 6.f * scale, position.y + 4.f * scale},
               draw::Anchor::TopLeft, true);

    const float iconSize = 28.f * scale;
    const float iconTop = position.y + 20.f * scale;
    float x = 6.f * scale;

    for (const Group &group: groupByType(captured)) {
        const std::string key = pieceTextureKey(group.piece);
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
        sprite.setPosition({x, iconTop});
        window.draw(sprite);

        if (group.count > 1) {
            draw::text(window, font, "x" + std::to_string(group.count),
                       draw::fontSize(11.f, scale), theme::COUNT_BADGE,
                       {x + iconSize, iconTop + iconSize - 2.f * scale},
                       draw::Anchor::TopRight, true);
        }

        x += iconSize + (group.count > 1 ? 6.f : 2.f) * scale;

        // Leave room for the clock and thinking text on the right.
        if (x + iconSize > layout.trayWidth - 100.f * scale) {
            break;
        }
    }

    if (lead > 0) {
        draw::text(window, font, "+" + std::to_string(lead), draw::fontSize(13.f, scale),
                   theme::LEAD, {x + 6.f * scale, iconTop + 6.f * scale},
                   draw::Anchor::TopLeft, true);
    }
}
