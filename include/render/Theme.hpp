#pragma once

// Colours and design-size constants shared by the renderers. The values are
// copied from the Python version's theme.py so both games look the same.

#include <SFML/Graphics/Color.hpp>

#include <string>

namespace theme {
    inline constexpr sf::Color BG{22, 22, 22};
    inline constexpr sf::Color TRAY_BG{52, 52, 52};
    inline constexpr sf::Color TRAY_BORDER{62, 62, 62};
    inline constexpr sf::Color LABEL{167, 167, 167};
    inline constexpr sf::Color LEAD{180, 220, 130};
    inline constexpr sf::Color COUNT_BADGE{220, 220, 220};

    // Move-history panel
    inline constexpr sf::Color PANEL_BG{26, 26, 26};
    inline constexpr sf::Color PANEL_HDR_BG{33, 33, 33};
    inline constexpr sf::Color PANEL_BORDER{46, 46, 46};
    inline constexpr sf::Color HIST_HDR_TEXT{88, 88, 88};
    inline constexpr sf::Color HIST_REVIEW_TEXT{110, 180, 100};
    inline constexpr sf::Color HIST_ROW_ALT{30, 30, 30};
    inline constexpr sf::Color HIST_ROW_HOVER{40, 40, 40};
    inline constexpr sf::Color HIST_NUM{138, 138, 138};
    inline constexpr sf::Color HIST_MOVE{190, 190, 190};
    inline constexpr sf::Color HIST_SEL_BG{46, 68, 42};
    inline constexpr sf::Color HIST_SEL_FG{140, 200, 100};
    inline constexpr sf::Color SCROLLBAR{58, 58, 58};
    inline constexpr sf::Color LIVE_BG_ACTIVE{32, 86, 32};
    inline constexpr sf::Color LIVE_BG_HOVER{42, 108, 42};
    inline constexpr sf::Color LIVE_BG_OFF{33, 33, 33};
    inline constexpr sf::Color LIVE_BORDER_ACTIVE{80, 155, 80};
    inline constexpr sf::Color LIVE_BORDER_OFF{50, 50, 50};
    inline constexpr sf::Color LIVE_TEXT_ACTIVE{190, 238, 190};
    inline constexpr sf::Color LIVE_TEXT_OFF{55, 55, 55};

    // Square highlights (light / dark square variants)
    inline constexpr sf::Color SQ_SELECTED_LIGHT{246, 246, 105};
    inline constexpr sf::Color SQ_SELECTED_DARK{186, 202, 43};
    inline constexpr sf::Color SQ_LAST_LIGHT{206, 210, 107};
    inline constexpr sf::Color SQ_LAST_DARK{170, 162, 58};
    inline constexpr sf::Color SQ_CHECK_LIGHT{220, 80, 80};
    inline constexpr sf::Color SQ_CHECK_DARK{168, 40, 40};

    struct BoardColours {
        sf::Color light;
        sf::Color dark;
    };

    // Names match the Python version's BOARD_THEMES. Unknown names fall back
    // to the default green board.
    inline BoardColours boardColours(const std::string &name) {
        if (name == "white_blue") return {{238, 238, 210}, {86, 118, 150}};
        if (name == "white_red") return {{238, 238, 210}, {150, 86, 86}};
        if (name == "colorblind_safe") return {{240, 240, 235}, {90, 130, 180}};
        return {{238, 238, 210}, {118, 150, 86}};
    }

    // Annotation arrow colours (right-click arrows). Names and colours match
    // the Python version's ARROW_THEMES; the alpha of 180 is part of the colour.
    inline constexpr const char *ARROW_THEME_NAMES[] = {"blue", "yellow", "green", "white", "black"};

    inline bool isArrowTheme(const std::string &name) {
        for (const char *known: ARROW_THEME_NAMES) {
            if (name == known) return true;
        }
        return false;
    }

    // Unknown names fall back to blue, the default.
    inline sf::Color arrowColour(const std::string &name) {
        if (name == "yellow") return {255, 200, 50, 180};
        if (name == "green") return {100, 220, 80, 180};
        if (name == "white") return {255, 255, 255, 180};
        if (name == "black") return {40, 40, 40, 180};
        return {0, 180, 255, 180};
    }

    // Menu screens
    inline constexpr sf::Color MENU_BG{18, 18, 18};
    inline constexpr sf::Color MENU_ACCENT{118, 150, 86};
    inline constexpr sf::Color MENU_ACCENT_BRIGHT{170, 220, 120};
    inline constexpr sf::Color MENU_BTN_NORM{38, 38, 38};
    inline constexpr sf::Color MENU_BTN_HOV{55, 55, 55};
    inline constexpr sf::Color MENU_BTN_DIS{30, 30, 30};
    inline constexpr sf::Color MENU_BTN_BORDER{70, 70, 70};
    inline constexpr sf::Color MENU_TEXT{220, 220, 220};
    inline constexpr sf::Color MENU_TEXT_SUB{150, 150, 150};
    inline constexpr sf::Color MENU_TEXT_DIS{118, 118, 118};
    inline constexpr sf::Color FOCUS_RING{140, 190, 250};
}
