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
        ExportPgn,
        Menu
    };

    explicit ActionBar(AssetManager &assets);

    // What the buttons need to know to grey themselves out.
    struct State {
        bool gameActive;   // false once the game has ended
        bool hasMoves;     // false before the first move
    };

    void draw(sf::RenderTarget &target, const BoardLayout &layout, sf::Vector2f mouse, State state);

    Action hitTest(sf::Vector2f mouse, const BoardLayout &layout, State state) const;

private:
    enum class Needs { Nothing, ActiveGame, Moves };

    struct Entry {
        Action action;
        const char *label;
        float width;         // design pixels
        sf::Color accent;    // fill and border tint; transparent = plain grey button
        Needs needs;
    };

    static bool enabled(const Entry &entry, State state);

    AssetManager &assets_;
    std::vector<Entry> entries_;

    // Rect of entry `index` at the current layout.
    sf::FloatRect rectFor(std::size_t index, const BoardLayout &layout) const;
};
