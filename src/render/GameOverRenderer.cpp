#include "../../include/render/GameOverRenderer.hpp"
#include "../../include/render/Draw.hpp"

namespace {
    // Python draws the overlay centred over the board area (left of the panel).
    float centreX(const BoardLayout &layout) {
        return layout.panelPosition.x / 2.f;
    }

    float centreY(const BoardLayout &layout) {
        return layout.panelPosition.y + layout.panelHeight / 2.f;
    }

    sf::FloatRect rectAt(const BoardLayout &layout, float x, float y, float w, float h) {
        return sf::FloatRect({x * layout.scale, y * layout.scale}, {w * layout.scale, h * layout.scale});
    }
}

GameOverRenderer::GameOverRenderer(AssetManager &assetManager, const Game &game)
    : assets(assetManager), game_(game) {
}

bool GameOverRenderer::visible() const {
    return game_.isOver() && !dismissed_;
}

void GameOverRenderer::dismiss() {
    dismissed_ = true;
}

void GameOverRenderer::reset() {
    dismissed_ = false;
}

std::string GameOverRenderer::headline(const Game &game) {
    if (const auto winner = game.winner()) {
        return *winner == chess::Color::WHITE ? "White Wins!" : "Black Wins!";
    }
    return "Draw";
}

std::string GameOverRenderer::subtitle(const Game &game) {
    switch (game.ending()) {
        case Ending::Checkmate: return "by Checkmate";
        case Ending::Stalemate: return "by Stalemate";
        case Ending::InsufficientMaterial: return "Insufficient Material";
        case Ending::ThreefoldRepetition: return "Threefold Repetition";
        case Ending::FiftyMoveRule: return "50-Move Rule";
        case Ending::Resignation: return "by Resignation";
        case Ending::DrawAgreement: return "by Agreement";
        case Ending::Timeout: return "on Time";
        case Ending::TimeoutDraw: return "Out of time, but no mating material";
        default: return "";
    }
}

// Same geometry as the Python overlay: two 130x42 buttons side by side, and
// a full-width Main Menu button under them.
sf::FloatRect GameOverRenderer::rematchRect(const BoardLayout &layout) const {
    const float cx = centreX(layout) / layout.scale, cy = centreY(layout) / layout.scale;
    return rectAt(layout, cx - 135.f, cy + 44.f, 130.f, 42.f);
}

sf::FloatRect GameOverRenderer::reviewRect(const BoardLayout &layout) const {
    const float cx = centreX(layout) / layout.scale, cy = centreY(layout) / layout.scale;
    return rectAt(layout, cx + 5.f, cy + 44.f, 130.f, 42.f);
}

sf::FloatRect GameOverRenderer::menuRect(const BoardLayout &layout) const {
    const float cx = centreX(layout) / layout.scale, cy = centreY(layout) / layout.scale;
    return rectAt(layout, cx - 135.f, cy + 96.f, 270.f, 36.f);
}

GameOverRenderer::Action GameOverRenderer::hitTest(sf::Vector2f mouse, const BoardLayout &layout) const {
    if (!visible()) return Action::None;
    if (rematchRect(layout).contains(mouse)) return Action::Rematch;
    if (reviewRect(layout).contains(mouse)) return Action::Review;
    if (menuRect(layout).contains(mouse)) return Action::MainMenu;
    return Action::None;
}

void GameOverRenderer::drawGameOver(sf::RenderWindow &window, const BoardLayout &layout, sf::Vector2f mouse) {
    // A new game (rematch, undo, new game) re-arms the overlay.
    if (!game_.isOver()) {
        dismissed_ = false;
    }
    if (!visible()) {
        return;
    }

    const sf::Font &font = assets.getFont("DejaVuSans");

    sf::RectangleShape cover(sf::Vector2f(window.getSize()));
    cover.setFillColor(sf::Color(0, 0, 0, 175));
    window.draw(cover);

    const float cx = centreX(layout);
    const float cy = centreY(layout);
    const std::string head = headline(game_);
    const bool win = head.find("Wins") != std::string::npos;

    draw::text(window, font, head, draw::fontSize(52.f, layout.scale),
               win ? sf::Color(255, 215, 0) : sf::Color(180, 180, 220),
               {cx, cy - 44.f * layout.scale}, draw::Anchor::Center, true);
    const std::string sub = subtitle(game_);
    if (!sub.empty()) {
        draw::text(window, font, sub, draw::fontSize(22.f, layout.scale), sf::Color(200, 200, 200),
                   {cx, cy + 8.f * layout.scale}, draw::Anchor::Center);
    }

    struct Btn { sf::FloatRect rect; const char *label; bool primary; };
    const Btn buttons[] = {
        {rematchRect(layout), "Rematch", true},
        {reviewRect(layout), "Review", false},
        {menuRect(layout), "Main Menu", false},
    };
    for (const Btn &b: buttons) {
        const bool hot = b.rect.contains(mouse);
        sf::Color fill, border, text;
        if (b.primary) {
            fill = hot ? sf::Color(80, 130, 80, 230) : sf::Color(55, 95, 55, 210);
            border = hot ? sf::Color(140, 200, 130) : sf::Color(95, 145, 90);
            text = hot ? sf::Color(225, 240, 220) : sf::Color(170, 170, 170);
        } else {
            fill = hot ? sf::Color(60, 60, 60, 210) : sf::Color(40, 40, 40, 190);
            border = hot ? sf::Color(160, 160, 160) : sf::Color(90, 90, 90);
            text = hot ? sf::Color(220, 220, 220) : sf::Color(170, 170, 170);
        }
        draw::roundedRect(window, b.rect, 8.f * layout.scale, fill, border, 1.f * layout.scale);
        draw::text(window, font, b.label, draw::fontSize(16.f, layout.scale), text,
                   {b.rect.position.x + b.rect.size.x / 2.f, b.rect.position.y + b.rect.size.y / 2.f},
                   draw::Anchor::Center, true);
    }
}
