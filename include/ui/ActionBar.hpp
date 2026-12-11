#pragma once

#include <SFML/Graphics.hpp>

#include <vector>

#include "../app/AssetManager.hpp"
#include "../render/BoardLayout.hpp"

// The row of small buttons in the top tray, right-aligned against the move
// history panel (Resign, Offer Draw, Menu).
class ActionBar {
public:
    enum class Action {
        None,
        Resign,
        OfferDraw,
        Menu
    };

    explicit ActionBar(AssetManager &assets);

    // `enabled` greys out the buttons that make no sense once the game is over.
    void draw(sf::RenderTarget &target, const BoardLayout &layout, sf::Vector2f mouse, bool gameActive);

    Action hitTest(sf::Vector2f mouse, const BoardLayout &layout, bool gameActive) const;

private:
    struct Entry {
        Action action;
        const char *label;
        float width;         // design pixels
        sf::Color accent;    // fill and border tint; transparent = plain grey button
        bool needsActiveGame;
    };

    AssetManager &assets_;
    std::vector<Entry> entries_;

    // Rect of entry `index` at the current layout.
    sf::FloatRect rectFor(std::size_t index, const BoardLayout &layout) const;
};
