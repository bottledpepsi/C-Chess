#pragma once

#include <SFML/Graphics.hpp>
#include <SFML/System/Vector2.hpp>

struct BoardLayout {
    float scale = 1.f;     // window size / design size; multiply design pixels by this
    bool flipped = false;  // true: Black at the bottom

    sf::Vector2f boardOrigin{0.f, 0.f};
    float squareSize = 1.f;
    float boardSize = 1.f; // squareSize * BoardConstants::BOARD_SIZE

    float trayWidth = 0.f;
    float trayHeight = 0.f;
    sf::Vector2f topTrayPosition{0.f, 0.f};
    sf::Vector2f bottomTrayPosition{0.f, 0.f};

    sf::Vector2f panelPosition{0.f, 0.f};
    float panelWidth = 0.f;
    float panelHeight = 0.f;

    // Fills the whole window, below which nothing else is drawn.
    static BoardLayout compute(sf::Vector2u windowSize, bool flipped = false);
};
