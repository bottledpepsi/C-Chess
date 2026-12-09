#include <SFML/Graphics.hpp>

#include <vector>
#include <utility>
#include <string>
#include <filesystem>
#include "../../include/app/AssetManager.hpp"
#include "../../include/app/Config.hpp"
#include "../../include/render/BoardConstants.hpp"
#include "../../include/render/BoardLayout.hpp"
#include "../../include/render/BoardRenderer.hpp"
#include "../../include/render/PieceRenderer.hpp"
#include "../../include/core/Game.hpp"
#include "../../include/input/InputHandler.hpp"
#include "../../include/render/PromotionRenderer.hpp"
#include "../../include/render/GameOverRenderer.hpp"
#include "../../include/render/TrayRenderer.hpp"
#include "../../include/render/MoveHistoryPanel.hpp"


#if defined(__APPLE__)
#include <mach-o/dyld.h>
#elif defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX   // stops windows.h breaking std::min and std::max
#include <windows.h>
#endif

std::filesystem::path executablePath() {
#if defined(__APPLE__)
    uint32_t size = 0;
    _NSGetExecutablePath(nullptr, &size); // asks how big the buffer must be
    std::string buffer(size, '\0');
    if (_NSGetExecutablePath(buffer.data(), &size) != 0) return {};
    return std::filesystem::canonical(buffer.c_str());
#elif defined(_WIN32)
    wchar_t buffer[MAX_PATH];
    const DWORD length = GetModuleFileNameW(nullptr, buffer, MAX_PATH);
    if (length == 0 || length == MAX_PATH) return {}; // failed or cut off
    return std::filesystem::path(buffer);
#else
    std::error_code error;
    const auto path = std::filesystem::read_symlink("/proc/self/exe", error);
    return error ? std::filesystem::path{} : path;
#endif
}

void setWorkingDirectoryToExecutablePath() {
    const std::filesystem::path path = executablePath();
    if (!path.empty()) {
        std::filesystem::current_path(path.parent_path());
    }
}

// Resizes the view to always match the window 1:1 in pixels (no
// letterboxing), so the window can be stretched freely. Layout of the
// board and UI within that space is handled separately by BoardLayout.
void updateView(sf::RenderWindow &window, sf::View &view) {
    const sf::Vector2u windowSize = window.getSize();

    view.setSize({
        static_cast<float>(windowSize.x),
        static_cast<float>(windowSize.y)
    });
    view.setCenter({
        static_cast<float>(windowSize.x) / 2.f,
        static_cast<float>(windowSize.y) / 2.f
    });

    window.setView(view);
}

int main() {
    setWorkingDirectoryToExecutablePath();

    const Config config = Config::load();

    AssetManager assets;

    if (!assets.loadFont(
        "DejaVuSans",
        "assets/fonts/DejaVuSans.ttf"
    )) {
        return 1;
    }

    const std::vector<std::pair<std::string, std::string> > pieceTextures = {
        {"b_bishop", "assets/images/b_bishop.png"},
        {"b_king", "assets/images/b_king.png"},
        {"b_knight", "assets/images/b_knight.png"},
        {"b_pawn", "assets/images/b_pawn.png"},
        {"b_queen", "assets/images/b_queen.png"},
        {"b_rook", "assets/images/b_rook.png"},
        {"w_bishop", "assets/images/w_bishop.png"},
        {"w_king", "assets/images/w_king.png"},
        {"w_knight", "assets/images/w_knight.png"},
        {"w_pawn", "assets/images/w_pawn.png"},
        {"w_queen", "assets/images/w_queen.png"},
        {"w_rook", "assets/images/w_rook.png"},
    };

    for (const auto &[name, path]: pieceTextures) {
        if (!assets.loadTexture(name, path)) {
            return 1;
        }
    }

    const std::vector<std::pair<std::string, std::string> > soundFiles = {
        {"move", "assets/audio/move.ogg"},
        {"capture", "assets/audio/capture.ogg"}
    };

    for (const auto &[name, path]: soundFiles) {
        if (!assets.loadSound(name, path)) {
            return 1;
        }
    }

    sf::ContextSettings settings;
    settings.antiAliasingLevel = 8;

    sf::RenderWindow window(
        sf::VideoMode({config.windowWidth, config.windowHeight}),
        "C-Chess",
        sf::Style::Default,
        sf::State::Windowed,
        settings
    );

    sf::View gameView(
        sf::FloatRect(
            {0.f, 0.f},
            {static_cast<float>(config.windowWidth), static_cast<float>(config.windowHeight)}
        )
    );

    updateView(window, gameView);

    // Margins (in pixels) kept around the board within the space between
    // the two trays; the board itself scales to fill whatever is left.
    constexpr float BOARD_SIDE_MARGIN = 40.f;
    constexpr float BOARD_VERTICAL_MARGIN = 20.f;

    BoardLayout layout = BoardLayout::compute(
        window.getSize(),
        TrayRenderer::TRAY_HEIGHT,
        BOARD_SIDE_MARGIN,
        BOARD_VERTICAL_MARGIN,
        MoveHistoryPanel::PANEL_WIDTH
    );

    if (config.startFullscreen) {
        window.create(
            sf::VideoMode::getDesktopMode(),
            "C-Chess",
            sf::Style::Default,
            sf::State::Fullscreen,
            settings
        );
    }

    Game game;
    BoardRenderer boardRenderer(game.board(), assets);
    TrayRenderer trayRenderer(assets);
    MoveHistoryPanel moveHistoryPanel(assets);
    PieceRenderer pieceRenderer(game.board(), assets);
    InputHandler inputHandler(
        game,
        window,
        gameView,
        assets.getSound("move"),
        assets.getSound("capture"),
        config
    );
    PromotionRenderer promotionRenderer(assets, inputHandler);
    GameOverRenderer gameOverRenderer(assets, inputHandler);

    window.setVerticalSyncEnabled(true);

    std::size_t lastRecordedRevision = game.revision();

    while (window.isOpen()) {
        while (const std::optional event = window.pollEvent()) {
            if (event->is<sf::Event::Resized>()) {
                updateView(window, gameView);
            }

            inputHandler.handleEvent(*event, layout);

            if (const auto *wheel = event->getIf<sf::Event::MouseWheelScrolled>()) {
                moveHistoryPanel.handleScroll(
                    wheel->delta,
                    window.mapPixelToCoords(wheel->position, gameView),
                    layout
                );
            }

            if (const auto *mouseButtonPressed = event->getIf<sf::Event::MouseButtonPressed>()) {
                if (mouseButtonPressed->button == sf::Mouse::Button::Left) {
                    const sf::Vector2f boardLocalPos =
                            window.mapPixelToCoords(mouseButtonPressed->position, gameView);
                    promotionRenderer.handleClick(boardLocalPos);
                }
            }
        }

        layout = BoardLayout::compute(
            window.getSize(),
            TrayRenderer::TRAY_HEIGHT,
            BOARD_SIDE_MARGIN,
            BOARD_VERTICAL_MARGIN,
            MoveHistoryPanel::PANEL_WIDTH,
            inputHandler.boardFlipped()
        );

        const float pixelScale = layout.squareSize / BoardConstants::REFERENCE_SQUARE_SIZE;
        boardRenderer.pixelScale = pixelScale;
        trayRenderer.pixelScale = pixelScale;
        moveHistoryPanel.pixelScale = pixelScale;

        window.clear();

        boardRenderer.drawBoard(
            window,
            layout,
            inputHandler.selectedSquare(),
            inputHandler.legalDestinations(),
            inputHandler.legalCaptures()
        );

        // Each tray shows what its owner has captured. The side at the
        // bottom of the board owns the bottom tray.
        const chess::Color bottomOwner = layout.flipped ? chess::Color::BLACK : chess::Color::WHITE;
        trayRenderer.drawTrays(
            window,
            layout,
            game.capturedBy(~bottomOwner),
            game.capturedBy(bottomOwner)
        );

        // Rebuilt on any change (new move, undo, new game), not just a
        // different move count.
        if (game.revision() != lastRecordedRevision) {
            moveHistoryPanel.clear();
            for (const std::string &moveText: game.moveText()) {
                moveHistoryPanel.addMove(moveText);
            }
            lastRecordedRevision = game.revision();
        }

        moveHistoryPanel.drawPanel(window, layout);

        pieceRenderer.drawPieces(window, layout);

        promotionRenderer.drawPromotion(window, layout);

        gameOverRenderer.drawGameOver(window, layout);

        window.display();
    }

    return 0;
}
