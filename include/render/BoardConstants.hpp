#pragma once

#include <cstdint>

class BoardConstants {
public:
    static constexpr uint8_t BOARD_SIZE = 8;

    // The Python version's fixed window is 852 x 766. The layout is worked
    // out at that "design size" and then scaled to the real window, so at
    // the design size every measurement below matches the Python game.
    static constexpr float DESIGN_WIDTH = 852.0f;
    static constexpr float DESIGN_HEIGHT = 766.0f;
    static constexpr float TRAY_HEIGHT = 70.0f;
    static constexpr float RANK_LABEL_WIDTH = 28.0f;
    static constexpr float FILE_LABEL_HEIGHT = 26.0f;
    static constexpr float PANEL_WIDTH = 220.0f;
    static constexpr float BOARD_PANEL_GAP = 4.0f;

    // Square size at the design size (600 px board / 8).
    static constexpr float REFERENCE_SQUARE_SIZE = 75.0f;
};
