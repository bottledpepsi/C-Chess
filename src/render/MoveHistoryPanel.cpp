#include "../../include/render/MoveHistoryPanel.hpp"
#include "../../include/render/Draw.hpp"
#include "../../include/render/Theme.hpp"

#include <algorithm>
#include <string>

namespace {
    // Design-size measurements, copied from the Python version's theme.py.
    constexpr float HEADER_HEIGHT = 30.f;
    constexpr float FOOTER_HEIGHT = 44.f;
    constexpr float ROW_HEIGHT = 26.f;
    constexpr float NUMBER_WIDTH = 26.f;
    constexpr float PADDING = 5.f;
}

MoveHistoryPanel::MoveHistoryPanel(AssetManager &assetManager)
    : assets(assetManager) {
}

void MoveHistoryPanel::setMoves(const std::vector<std::string> &moveText) {
    moves = moveText;
}

void MoveHistoryPanel::handleScroll(
    const float wheelDelta,
    const sf::Vector2f position,
    const BoardLayout &layout
) {
    const sf::FloatRect bounds(layout.panelPosition, {layout.panelWidth, layout.panelHeight});
    if (!bounds.contains(position)) {
        return;
    }

    // One wheel notch moves three rows; wheel up shows earlier moves.
    scrollOffset = std::clamp(
        scrollOffset - wheelDelta * 3.f * ROW_HEIGHT * layout.scale, 0.f, maxScroll
    );
}

MoveHistoryPanel::Hit MoveHistoryPanel::hitTest(const sf::Vector2f position) const {
    if (liveRect.contains(position)) {
        return {Hit::Kind::Live, 0};
    }

    for (const auto &[rect, ply]: plyRects) {
        if (rect.contains(position)) {
            return {Hit::Kind::Ply, ply};
        }
    }

    return {};
}

void MoveHistoryPanel::drawPanel(
    sf::RenderWindow &window,
    const BoardLayout &layout,
    const std::optional<std::size_t> reviewPly,
    const sf::Vector2f mousePosition
) {
    const sf::Font &font = assets.getFont("DejaVuSans");
    const float scale = layout.scale;
    const float x = layout.panelPosition.x;
    const float width = layout.panelWidth;
    const float height = layout.panelHeight;

    const float headerHeight = HEADER_HEIGHT * scale;
    const float footerHeight = FOOTER_HEIGHT * scale;
    const float rowHeight = ROW_HEIGHT * scale;
    const float padding = PADDING * scale;
    const float numberWidth = NUMBER_WIDTH * scale;
    const float moveWidth = (width - numberWidth - 2.f * padding) / 2.f;

    sf::RectangleShape rect;

    // Panel background and its left border
    rect.setSize({width, height});
    rect.setPosition({x, 0.f});
    rect.setFillColor(theme::PANEL_BG);
    window.draw(rect);

    rect.setSize({std::max(1.f, scale), height});
    rect.setFillColor(theme::PANEL_BORDER);
    window.draw(rect);

    plyRects.clear();

    const std::size_t totalPlies = moves.size();
    const std::size_t rowCount = (totalPlies + 1) / 2;
    const std::size_t currentPly = reviewPly.value_or(totalPlies);

    // ---- Move list (clipped to the area between header and footer) ----
    const float listTop = headerHeight;
    const float listBottom = height - footerHeight;
    const float listHeight = std::max(listBottom - listTop, 1.f);

    const float contentHeight = static_cast<float>(rowCount) * rowHeight;
    maxScroll = std::max(0.f, contentHeight - listHeight);

    // Keep the current move in view whenever it changes (new move, review
    // step); otherwise the mouse wheel is in charge.
    if (currentPly != lastShownPly) {
        lastShownPly = currentPly;
        if (currentPly > 0) {
            const float rowTop = static_cast<float>((currentPly - 1) / 2) * rowHeight;
            if (rowTop < scrollOffset) {
                scrollOffset = rowTop;
            } else if (rowTop + rowHeight > scrollOffset + listHeight) {
                scrollOffset = rowTop + rowHeight - listHeight;
            }
        } else {
            scrollOffset = 0.f;
        }
    }
    scrollOffset = std::clamp(scrollOffset, 0.f, maxScroll);

    const sf::Vector2f windowSize(window.getSize());
    const sf::View previousView = window.getView();

    const sf::FloatRect listRect({x, listTop}, {width, listHeight});
    sf::View clipView(listRect);
    clipView.setViewport(sf::FloatRect(
        {listRect.position.x / windowSize.x, listRect.position.y / windowSize.y},
        {listRect.size.x / windowSize.x, listRect.size.y / windowSize.y}
    ));
    window.setView(clipView);

    const unsigned int numberSize = draw::fontSize(11.f, scale);
    const unsigned int moveSize = draw::fontSize(13.f, scale);

    for (std::size_t row = 0; row < rowCount; ++row) {
        const float rowY = listTop + static_cast<float>(row) * rowHeight - scrollOffset;
        if (rowY + rowHeight < listTop || rowY > listBottom) {
            continue;
        }

        rect.setSize({width, rowHeight});
        rect.setPosition({x, rowY});
        rect.setFillColor(row % 2 == 0 ? theme::HIST_ROW_ALT : theme::PANEL_BG);
        window.draw(rect);

        draw::text(window, font, std::to_string(row + 1) + ".", numberSize, theme::HIST_NUM,
                   {x + padding, rowY + rowHeight / 2.f}, draw::Anchor::MidLeft);

        for (std::size_t side = 0; side < 2; ++side) {
            const std::size_t index = row * 2 + side;
            if (index >= totalPlies) {
                break;
            }

            const std::size_t ply = index + 1;
            const sf::FloatRect moveRect(
                {x + padding + numberWidth + static_cast<float>(side) * moveWidth, rowY},
                {moveWidth, rowHeight}
            );

            const bool selected = currentPly == ply;
            // Only the part of the row inside the list can be hovered/clicked.
            const bool hovered = listRect.contains(mousePosition) && moveRect.contains(mousePosition);

            if (selected) {
                draw::roundedRect(window, moveRect, 3.f * scale, theme::HIST_SEL_BG);
            } else if (hovered) {
                draw::roundedRect(window, moveRect, 3.f * scale, theme::HIST_ROW_HOVER);
            }

            draw::text(window, font, moves[index], moveSize,
                       selected ? theme::HIST_SEL_FG : theme::HIST_MOVE,
                       {moveRect.position.x + 4.f * scale, rowY + rowHeight / 2.f},
                       draw::Anchor::MidLeft, true);

            if (const sf::FloatRect visible = moveRect.findIntersection(listRect).value_or(sf::FloatRect());
                visible.size.x > 0.f && visible.size.y > 0.f) {
                plyRects.emplace_back(visible, ply);
            }
        }
    }

    // Scrollbar
    if (maxScroll > 0.f) {
        const float barHeight = std::max(20.f * scale, listHeight * listHeight / contentHeight);
        const float barY = listTop + (listHeight - barHeight) * (scrollOffset / maxScroll);
        draw::roundedRect(window, {{x + width - 5.f * scale, barY}, {4.f * scale, barHeight}},
                          2.f * scale, theme::SCROLLBAR);
    }

    window.setView(previousView);

    // ---- Header ----
    rect.setSize({width, headerHeight});
    rect.setPosition({x, 0.f});
    rect.setFillColor(theme::PANEL_HDR_BG);
    window.draw(rect);

    rect.setSize({width, std::max(1.f, scale)});
    rect.setPosition({x, headerHeight});
    rect.setFillColor(theme::PANEL_BORDER);
    window.draw(rect);

    draw::text(window, font, "MOVE HISTORY", draw::fontSize(10.f, scale), theme::HIST_HDR_TEXT,
               {x + padding + 2.f * scale, headerHeight / 2.f}, draw::Anchor::MidLeft, true);

    if (reviewPly.has_value()) {
        draw::text(window, font, "\xE2\x97\x8F REVIEW", draw::fontSize(10.f, scale),
                   theme::HIST_REVIEW_TEXT, {x + width - padding, headerHeight / 2.f},
                   draw::Anchor::MidRight, true);
    }

    // ---- Footer: the Live button ----
    const float footerY = height - footerHeight;

    rect.setSize({width, footerHeight});
    rect.setPosition({x, footerY});
    rect.setFillColor(theme::PANEL_BG);
    window.draw(rect);

    rect.setSize({width, std::max(1.f, scale)});
    rect.setFillColor(theme::PANEL_BORDER);
    window.draw(rect);

    const float margin = 6.f * scale;
    liveRect = sf::FloatRect({x + margin, footerY + margin},
                             {width - 2.f * margin, footerHeight - 2.f * margin});

    const bool isLive = !reviewPly.has_value();
    const bool hovered = liveRect.contains(mousePosition) && !isLive;

    draw::roundedRect(
        window, liveRect, 6.f * scale,
        isLive ? theme::LIVE_BG_OFF : (hovered ? theme::LIVE_BG_HOVER : theme::LIVE_BG_ACTIVE),
        isLive ? theme::LIVE_BORDER_OFF : theme::LIVE_BORDER_ACTIVE
    );

    draw::text(window, font, isLive ? "\xE2\x97\x8F LIVE" : "Live", draw::fontSize(13.f, scale),
               isLive ? theme::LIVE_TEXT_OFF : theme::LIVE_TEXT_ACTIVE,
               {liveRect.position.x + liveRect.size.x / 2.f,
                liveRect.position.y + liveRect.size.y / 2.f},
               draw::Anchor::Center, true);
}
