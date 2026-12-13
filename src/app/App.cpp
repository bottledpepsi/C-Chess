#include <SFML/Graphics.hpp>

#include <iostream>
#include <optional>
#include <algorithm>
#include <vector>
#include <utility>
#include <string>
#include <filesystem>
#include "../../include/app/AssetManager.hpp"
#include "../../include/app/Config.hpp"
#include "../../include/app/OpenUrl.hpp"
#include "../../include/render/BoardConstants.hpp"
#include "../../include/render/BoardLayout.hpp"
#include "../../include/ui/ActionBar.hpp"
#include "../../include/ui/MenuScreen.hpp"
#include "../../include/ui/Overlays.hpp"
#include "../../include/ui/PreferencesScreen.hpp"
#include "../../include/ui/Toast.hpp"
#include "../../include/ui/TimeControlScreen.hpp"
#include "../../include/render/ArrowRenderer.hpp"
#include "../../include/render/BoardRenderer.hpp"
#include "../../include/render/ClockRenderer.hpp"
#include "../../include/render/PieceRenderer.hpp"
#include "../../include/core/Game.hpp"
#include "../../include/core/Animation.hpp"
#include "../../include/core/Clock.hpp"
#include "../../include/core/Pgn.hpp"
#include "../../include/core/SaveGame.hpp"
#include "../../include/core/TimeControl.hpp"
#include "../../include/input/BoardCoords.hpp"
#include "../../include/input/InputHandler.hpp"
#include "../../include/render/PromotionRenderer.hpp"
#include "../../include/render/GameOverRenderer.hpp"
#include "../../include/render/TrayRenderer.hpp"
#include "../../include/render/MoveHistoryPanel.hpp"
#include "../../include/render/Theme.hpp"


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

void logWindowInfo(const sf::RenderWindow &window, const char *reason) {
    const sf::Vector2u size = window.getSize();
    const sf::VideoMode desktop = sf::VideoMode::getDesktopMode();
    const sf::ContextSettings ctx = window.getSettings();

    std::cout << "[window] " << reason << '\n'
              << "  size:          " << size.x << " x " << size.y << '\n'
              << "  desktop mode:  " << desktop.size.x << " x " << desktop.size.y
              << " (" << desktop.bitsPerPixel << " bpp)\n"
              << "  anti-aliasing: " << ctx.antiAliasingLevel << '\n'
              << "  vsync:         enabled (set after create)\n";

#if defined(_WIN32)
    // SFML 3.1 VideoMode has no refreshRate; query the primary display via GDI.
    if (HDC hdc = GetDC(nullptr)) {
        const int hz = GetDeviceCaps(hdc, VREFRESH);
        ReleaseDC(nullptr, hdc);
        std::cout << "  refresh rate:  " << hz << " Hz (primary display, Win32 VREFRESH)\n";
    }
#else
    std::cout << "  refresh rate:  (not queried on this platform; VSync tracks the monitor)\n";
#endif
    std::cout << std::flush;
}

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

    Config config = Config::load();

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

    // Optional: dedicated sounds for check, checkmate and drawn games. If a
    // file is missing the game plays the capture sound instead, as the
    // Python game does.
    const std::vector<std::pair<std::string, std::string> > optionalSounds = {
        {"check", "assets/audio/check.ogg"},
        {"checkmate", "assets/audio/checkmate.ogg"},
        {"draw", "assets/audio/draw.ogg"}
    };
    for (const auto &[name, path]: optionalSounds) {
        assets.loadSound(name, path);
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

    BoardLayout layout = BoardLayout::compute(window.getSize());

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
    BoardRenderer boardRenderer(game, assets, config.boardTheme);
    TrayRenderer trayRenderer(assets);
    MoveHistoryPanel moveHistoryPanel(assets);
    PieceRenderer pieceRenderer(game, assets);
    InputHandler inputHandler(
        game,
        window,
        gameView,
        assets.getSound("move"),
        assets.getSound("capture"),
        config
    );
    if (assets.hasSound("check")) inputHandler.setCueSound(SoundCue::Check, assets.getSound("check"));
    if (assets.hasSound("checkmate")) inputHandler.setCueSound(SoundCue::Checkmate, assets.getSound("checkmate"));
    if (assets.hasSound("draw")) inputHandler.setCueSound(SoundCue::Draw, assets.getSound("draw"));
    PromotionRenderer promotionRenderer(assets, inputHandler);
    GameOverRenderer gameOverRenderer(assets, game);
    ActionBar actionBar(assets);
    Overlays overlays(assets);
    Toast toast(assets);
    ClockRenderer clockRenderer(assets);
    ArrowRenderer arrowRenderer;

    window.setVerticalSyncEnabled(true);
    logWindowInfo(window, config.startFullscreen ? "startup (fullscreen)" : "startup (windowed)");
    
    enum class Screen { Menu, TimeControl, Preferences, Playing };
    Screen screen = Screen::Menu;

    // At most one dialog is open at a time; while it is, the game ignores
    // the board, history and buttons behind it.
    enum class Modal { None, ConfirmResign, ConfirmDrawOffer, ConfirmDrawAccept, GameMenu };
    Modal modal = Modal::None;
    auto sideName = [](chess::Color c) { return c == chess::Color::WHITE ? "White" : "Black"; };

    float volume = static_cast<float>(config.volume) / 100.f;
    bool draggingVolume = false;      // the game menu's slider

    // Volume changes apply while the slider moves; the setting is written to
    // config.toml (and a sound plays so you can hear it) when it is let go.
    auto applyVolume = [&](float v) {
        volume = v;
        inputHandler.setVolume(v);
    };
    auto commitVolume = [&]() {
        Config::saveVolume(static_cast<unsigned int>(volume * 100.f + 0.5f));
        inputHandler.previewSound();
    };

    MenuScreen menuScreen(assets);
    TimeControlScreen timeControlScreen(assets);
    if (!theme::isArrowTheme(config.arrowTheme)) {
        config.arrowTheme = "blue";   // an unknown name in config.toml
    }
    PreferencesScreen preferencesScreen(assets, config.boardTheme, config.arrowTheme, volume,
                                        config.soundEnabled, config.reducedMotion);
    // Where "Back" on the Preferences screen leads: the main menu, or the
    // game it was opened from.
    Screen preferencesReturn = Screen::Menu;
    auto openPreferences = [&](Screen from) {
        preferencesReturn = from;
        preferencesScreen.setVolume(volume);   // it may have changed in the game menu
        screen = Screen::Preferences;
    };
    menuScreen.setWebsite(isSafeWebUrl(config.websiteUrl) ? config.websiteUrl : "");

    // ---- Saved game ------------------------------------------------------
    std::string activeTimeControl = "none";
    std::optional<Clock> clock;          // empty for an untimed game
    std::size_t lastClockPly = 0;
    sf::Clock wallClock;

    // ---- Animation ---------------------------------------------------------
    anim::SlideAnimation slideAnim;
    anim::FlipAnimation flipAnim;
    bool pendingFlip = false;   // a move was played; turn the board once its slide ends
    auto nowMs = [&]() -> std::int64_t { return wallClock.getElapsedTime().asMilliseconds(); };
    auto resetAnimations = [&]() {
        slideAnim.clear();
        flipAnim.cancel();
        pendingFlip = false;
    };

    // Every move a player makes slides its piece into place (from where the
    // mouse let go, for a drag) and, in a two-player game, queues a board turn.
    inputHandler.setOnMovePlayed([&](const InputHandler::MovePlayed &move) {
        if (!config.reducedMotion) {
            const BoardLayout current = BoardLayout::compute(window.getSize(), inputHandler.boardFlipped());
            auto centreOf = [&](chess::Square sq) {
                const sf::Vector2f topLeft = BoardCoords::squareToScreen(sq, current);
                return anim::Point{topLeft.x + current.squareSize / 2.f, topLeft.y + current.squareSize / 2.f};
            };
            const anim::Point from = move.startPos ? anim::Point{move.startPos->x, move.startPos->y}
                                                   : centreOf(move.from);
            slideAnim.start({from, centreOf(move.to), move.piece, move.to}, nowMs());
            inputHandler.setBoardLocked(true);
        }
        if (config.autoFlip && !game.isOver()) {
            pendingFlip = true;
        }
    });
    bool saveExists = false;
    bool confirmReplaceSave = false;   // "start a new game over your saved one?"

    auto describeSave = [](const SavedGame &save) {
        const std::size_t plies = save.moves.size();
        const TimeControl *tc = findTimeControl(save.timeControl);
        return std::to_string(plies) + (plies == 1 ? " move" : " moves") + "  -  " +
               (tc ? tc->label : std::string("No clock"));
    };

    auto refreshSaveCard = [&]() {
        SavedGame save;
        switch (readSave(save)) {
            case ReadResult::Missing:
                saveExists = false;
                menuScreen.setSave(false, true, "");
                break;
            case ReadResult::Ok:
                saveExists = true;
                menuScreen.setSave(true, true, describeSave(save));
                break;
            case ReadResult::Unreadable:
                saveExists = true;
                menuScreen.setSave(true, false, "This save file could not be read");
                break;
        }
    };

    // Writes the current game to disk, or removes the save once there is
    // nothing worth resuming (no moves yet, or the game has ended).
    auto persist = [&]() {
        if (game.isOver() || game.plyCount() == 0) {
            deleteSave();
            saveExists = false;
            return;
        }
        SavedGame save;
        save.moves = game.uciMoves();
        save.timeControl = activeTimeControl;
        if (clock) {
            save.whiteMs = clock->remaining(chess::Color::WHITE);
            save.blackMs = clock->remaining(chess::Color::BLACK);
        }
        writeSave(save);
        saveExists = true;
    };
    std::size_t lastSavedRevision = game.revision();

    // Begins a fresh game with the chosen time control.
    auto startNewGame = [&]() {
        resetAnimations();
        game.newGame();
        inputHandler.clearArrows();
        inputHandler.cancelSelection();
        gameOverRenderer.reset();
        modal = Modal::None;
        const TimeControl *tc = findTimeControl(activeTimeControl);
        clock = tc ? Clock::fromTimeControl(*tc) : std::nullopt;
        lastClockPly = 0;
    };
    refreshSaveCard();

    std::size_t lastRecordedRevision = game.revision();
    moveHistoryPanel.setMoves(game.moveText());

    while (window.isOpen()) {
        // The board ignores presses while a piece slides or the board turns.
        {
            const std::int64_t t = nowMs();
            inputHandler.setBoardLocked(slideAnim.active(t) || flipAnim.active(t));
        }

        while (const std::optional event = window.pollEvent()) {
            if (event->is<sf::Event::Resized>()) {
                updateView(window, gameView);
            }

            const sf::Vector2u windowSize = window.getSize();

            // ---- Menu screens -------------------------------------------
            if (screen != Screen::Playing) {
                if (event->is<sf::Event::Closed>()) {
                    window.close();
                    continue;
                }

                if (const auto *key = event->getIf<sf::Event::KeyPressed>()) {
                    if (key->code == sf::Keyboard::Key::F11) {
                        inputHandler.toggleFullscreen();
                        continue;
                    }
                }

                // "Replace your saved game?" gets all input while it is open.
                if (confirmReplaceSave) {
                    if (const auto *click = event->getIf<sf::Event::MouseButtonPressed>()) {
                        if (click->button == sf::Mouse::Button::Left) {
                            const sf::Vector2f pos = window.mapPixelToCoords(click->position, gameView);
                            const auto hit = overlays.hitConfirm(pos, windowSize);
                            if (hit == Overlays::ConfirmHit::Cancel) {
                                confirmReplaceSave = false;
                            } else if (hit == Overlays::ConfirmHit::Confirm) {
                                confirmReplaceSave = false;
                                screen = Screen::TimeControl;   // the old save goes when the new game begins
                            }
                        }
                    } else if (const auto *key = event->getIf<sf::Event::KeyPressed>()) {
                        if (key->code == sf::Keyboard::Key::Escape) {
                            confirmReplaceSave = false;
                        }
                    }
                    continue;
                }

                MenuScreen::Action menuAction = MenuScreen::Action::None;
                TimeControlScreen::Action timeAction = TimeControlScreen::Action::None;
                PreferencesScreen::Action prefAction = PreferencesScreen::Action::None;

                if (const auto *click = event->getIf<sf::Event::MouseButtonPressed>()) {
                    if (click->button == sf::Mouse::Button::Left) {
                        const sf::Vector2f pos = window.mapPixelToCoords(click->position, gameView);
                        if (screen == Screen::Menu) {
                            menuAction = menuScreen.handleClick(pos, windowSize);
                        } else if (screen == Screen::Preferences) {
                            prefAction = preferencesScreen.handleClick(pos, windowSize);
                        } else {
                            timeAction = timeControlScreen.handleClick(pos, windowSize);
                        }
                    }
                } else if (const auto *moved = event->getIf<sf::Event::MouseMoved>()) {
                    if (screen == Screen::Preferences) {
                        prefAction = preferencesScreen.handleMove(
                            window.mapPixelToCoords(moved->position, gameView), windowSize);
                    }
                } else if (const auto *released = event->getIf<sf::Event::MouseButtonReleased>()) {
                    if (screen == Screen::Preferences && released->button == sf::Mouse::Button::Left) {
                        prefAction = preferencesScreen.handleRelease();
                    }
                } else if (const auto *key = event->getIf<sf::Event::KeyPressed>()) {
                    if (screen == Screen::Menu) {
                        menuAction = menuScreen.handleKey(key->code, key->shift);
                    } else if (screen == Screen::Preferences) {
                        prefAction = preferencesScreen.handleKey(key->code, key->shift);
                    } else {
                        timeAction = timeControlScreen.handleKey(key->code, key->shift);
                    }
                }

                if (menuAction == MenuScreen::Action::Resume) {
                    SavedGame save;
                    const bool loaded = readSave(save) == ReadResult::Ok && game.loadMoves(save.moves);
                    if (loaded) {
                        activeTimeControl = findTimeControl(save.timeControl) ? save.timeControl : "none";
                        clock = Clock::fromTimeControl(*findTimeControl(activeTimeControl));
                        if (clock) {
                            if (save.whiteMs >= 0 && save.blackMs >= 0) {
                                clock->setTimes(save.whiteMs, save.blackMs);
                            }
                            clock->setActive(game.board().sideToMove());
                        }
                        lastClockPly = game.plyCount();
                        resetAnimations();
                        inputHandler.clearArrows();
                        inputHandler.cancelSelection();
                        gameOverRenderer.reset();
                        modal = Modal::None;
                        menuScreen.setNotice("");
                        screen = Screen::Playing;
                    } else {
                        menuScreen.setNotice("That saved game could not be read.");
                        refreshSaveCard();
                    }
                } else if (menuAction == MenuScreen::Action::PlayFriend) {
                    if (saveExists) {
                        confirmReplaceSave = true;
                    } else {
                        screen = Screen::TimeControl;
                    }
                } else if (menuAction == MenuScreen::Action::Preferences) {
                    openPreferences(Screen::Menu);
                } else if (menuAction == MenuScreen::Action::OpenWebsite) {
                    openUrl(config.websiteUrl);
                } else if (menuAction == MenuScreen::Action::Quit) {
                    window.close();
                }

                if (prefAction == PreferencesScreen::Action::Back) {
                    screen = preferencesReturn;
                } else if (prefAction == PreferencesScreen::Action::ArrowThemeChanged) {
                    config.arrowTheme = preferencesScreen.arrowTheme();
                    Config::saveArrowTheme(config.arrowTheme);
                } else if (prefAction == PreferencesScreen::Action::SoundToggled) {
                    config.soundEnabled = preferencesScreen.soundEnabled();
                    inputHandler.setMuted(!config.soundEnabled);
                    Config::saveSoundEnabled(config.soundEnabled);
                    inputHandler.previewSound();   // silent when turned off
                } else if (prefAction == PreferencesScreen::Action::MotionToggled) {
                    config.reducedMotion = preferencesScreen.reducedMotion();
                    Config::saveReducedMotion(config.reducedMotion);
                    if (config.reducedMotion) {
                        resetAnimations();   // finish whatever was moving at once
                    }
                } else if (prefAction == PreferencesScreen::Action::VolumeChanged) {
                    applyVolume(preferencesScreen.volume());
                } else if (prefAction == PreferencesScreen::Action::VolumeCommitted) {
                    applyVolume(preferencesScreen.volume());
                    commitVolume();
                } else if (prefAction == PreferencesScreen::Action::ThemeChanged) {
                    boardRenderer.setTheme(preferencesScreen.theme());
                    Config::saveBoardTheme(preferencesScreen.theme());
                }

                if (timeAction == TimeControlScreen::Action::Back) {
                    screen = Screen::Menu;
                } else if (timeAction == TimeControlScreen::Action::Start) {
                    activeTimeControl = timeControlScreen.selected().key;
                    startNewGame();
                    menuScreen.setNotice("");
                    screen = Screen::Playing;
                }
                continue;
            }

            // ---- Playing ------------------------------------------------
            if (event->is<sf::Event::Closed>()) {
                persist();
                window.close();
                continue;
            }

            // A dialog is open: it gets every click, and Escape closes it.
            if (modal != Modal::None) {
                if (const auto *key = event->getIf<sf::Event::KeyPressed>()) {
                    if (key->code == sf::Keyboard::Key::Escape) {
                        if (draggingVolume) {
                            draggingVolume = false;
                            commitVolume();
                        }
                        modal = Modal::None;
                    } else if (key->code == sf::Keyboard::Key::F11) {
                        inputHandler.toggleFullscreen();
                    }
                } else if (const auto *moved = event->getIf<sf::Event::MouseMoved>()) {
                    if (draggingVolume) {
                        applyVolume(overlays.volumeAt(
                            window.mapPixelToCoords(moved->position, gameView).x, layout, windowSize));
                    }
                } else if (const auto *released = event->getIf<sf::Event::MouseButtonReleased>()) {
                    if (draggingVolume && released->button == sf::Mouse::Button::Left) {
                        draggingVolume = false;
                        commitVolume();
                    }
                } else if (const auto *click = event->getIf<sf::Event::MouseButtonPressed>()) {
                    if (click->button == sf::Mouse::Button::Left) {
                        const sf::Vector2f pos = window.mapPixelToCoords(click->position, gameView);
                        if (modal == Modal::GameMenu && overlays.onVolumeSlider(pos, layout, windowSize)) {
                            draggingVolume = true;
                            applyVolume(overlays.volumeAt(pos.x, layout, windowSize));
                        } else if (modal == Modal::GameMenu) {
                            const auto hit = overlays.hitGameMenu(pos, layout, windowSize);
                            if (hit == Overlays::MenuHit::MainMenu) {
                                persist();
                                refreshSaveCard();
                                screen = Screen::Menu;
                                modal = Modal::None;
                            } else if (hit == Overlays::MenuHit::Preferences) {
                                modal = Modal::None;
                                openPreferences(Screen::Playing);
                            } else if (hit == Overlays::MenuHit::Resume) {
                                modal = Modal::None;
                            }
                        } else {
                            const auto hit = overlays.hitConfirm(pos, windowSize);
                            if (hit == Overlays::ConfirmHit::Cancel) {
                                modal = Modal::None;
                            } else if (hit == Overlays::ConfirmHit::Confirm) {
                                if (modal == Modal::ConfirmResign) {
                                    game.resign(game.board().sideToMove());
                                    inputHandler.cancelSelection();
                                    modal = Modal::None;
                                } else if (modal == Modal::ConfirmDrawOffer) {
                                    modal = Modal::ConfirmDrawAccept;
                                } else {
                                    game.agreeDraw();
                                    inputHandler.cancelSelection();
                                    modal = Modal::None;
                                }
                            }
                        }
                    }
                }
                continue;
            }

            // The game-over screen takes the mouse until it is dismissed.
            if (gameOverRenderer.visible() && !slideAnim.active(nowMs())) {
                if (const auto *click = event->getIf<sf::Event::MouseButtonPressed>()) {
                    if (click->button == sf::Mouse::Button::Left) {
                        const sf::Vector2f pos = window.mapPixelToCoords(click->position, gameView);
                        switch (gameOverRenderer.hitTest(pos, layout)) {
                            case GameOverRenderer::Action::Rematch:
                                startNewGame();   // same time control as before
                                break;
                            case GameOverRenderer::Action::Review:
                                gameOverRenderer.dismiss();
                                break;
                            case GameOverRenderer::Action::MainMenu:
                                persist();          // a finished game leaves no save
                                refreshSaveCard();
                                screen = Screen::Menu;
                                break;
                            case GameOverRenderer::Action::None:
                                break;
                        }
                    }
                    continue;
                }
            }

            // The buttons in the top tray.
            if (const auto *click = event->getIf<sf::Event::MouseButtonPressed>()) {
                if (click->button == sf::Mouse::Button::Left) {
                    const sf::Vector2f pos = window.mapPixelToCoords(click->position, gameView);
                    switch (actionBar.hitTest(pos, layout, {!game.isOver(), game.plyCount() > 0})) {
                        case ActionBar::Action::Resign:
                            modal = Modal::ConfirmResign;
                            continue;
                        case ActionBar::Action::OfferDraw:
                            modal = Modal::ConfirmDrawOffer;
                            continue;
                        case ActionBar::Action::ExportPgn: {
                            PgnInfo info;
                            info.date = todayPgnDate();
                            info.timeControl = activeTimeControl;
                            if (const auto path = writePgnFile(buildPgn(game, info))) {
                                toast.show("PGN saved: " + path->filename().string());
                                std::cout << "PGN written to " << path->string() << std::endl;
                            } else {
                                toast.show("Could not save the PGN file");
                            }
                            continue;
                        }
                        case ActionBar::Action::Menu:
                            modal = Modal::GameMenu;
                            continue;
                        case ActionBar::Action::None:
                            break;
                    }
                }
            }

            if (const auto *key = event->getIf<sf::Event::KeyPressed>()) {
                if (key->code == sf::Keyboard::Key::N) {
                    startNewGame();
                    continue;
                }
                if (key->code == sf::Keyboard::Key::U && clock) {
                    continue;   // no takebacks in a timed game
                }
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
                    if (!slideAnim.active(nowMs())) {
                        promotionRenderer.handleClick(boardLocalPos);
                    }

                    // Clicking a move in the history reviews that position.
                    const MoveHistoryPanel::Hit hit = moveHistoryPanel.hitTest(boardLocalPos);
                    if (hit.kind == MoveHistoryPanel::Hit::Kind::Live) {
                        game.setReviewPly(std::nullopt);
                        inputHandler.cancelSelection();
                    } else if (hit.kind == MoveHistoryPanel::Hit::Kind::Ply) {
                        game.setReviewPly(hit.ply);
                        inputHandler.cancelSelection();
                    }
                }
            }
        }

        const std::int64_t frameNow = nowMs();

        // If the button came up somewhere the game never heard about, drop
        // the drag rather than leave a piece stuck to the mouse.
        if (inputHandler.dragPending() && !sf::Mouse::isButtonPressed(sf::Mouse::Button::Left)) {
            inputHandler.cancelDrag();
        }

        // Keep the dragged piece locked to the mouse at full refresh rate
        if (inputHandler.dragPending()) {
            inputHandler.updateDragFromMouse();
        }

        // Board turn (two-player games). It waits for the move's slide to
        // land, then runs: pause, narrow, swap sides at the middle, widen.
        if (screen == Screen::Playing) {
            if (pendingFlip && !slideAnim.active(frameNow)) {
                flipAnim.cancel();
                pendingFlip = false;
                const bool target = game.board().sideToMove() == chess::Color::BLACK;
                if (config.reducedMotion) {
                    inputHandler.setBoardFlipped(target);
                } else {
                    flipAnim.start(frameNow, target);
                }
            }
            if (const auto orientation = flipAnim.update(frameNow)) {
                inputHandler.setBoardFlipped(*orientation);
            }
            // Safety net: whatever happened, when nothing is moving the board
            // faces the side to move.
            if (config.autoFlip && !flipAnim.active(frameNow) && !pendingFlip &&
                !slideAnim.active(frameNow) && !game.isReviewing() && !game.isOver()) {
                const bool correct = game.board().sideToMove() == chess::Color::BLACK;
                if (inputHandler.boardFlipped() != correct) {
                    inputHandler.setBoardFlipped(correct);
                }
            }
        }

        layout = BoardLayout::compute(window.getSize(), inputHandler.boardFlipped());

        // The clock: hand over after each move, run while play is live, and
        // end the game when a side flags. It keeps running while you review
        // earlier positions; dialogs and game over pause it.
        if (clock && screen != Screen::Playing) {
            clock->stop();   // on a menu: nobody is charged for the time away
        }
        if (clock && screen == Screen::Playing) {
            const std::size_t ply = game.plyCount();
            if (ply == lastClockPly + 1) {
                clock->switchSide();
            }
            lastClockPly = ply;

            if (modal == Modal::None && !game.isOver() && !slideAnim.active(frameNow)) {
                clock->tick(frameNow);
                if (const auto flagged = clock->flagged()) {
                    game.endOnTime(*flagged);
                    inputHandler.cancelSelection();
                }
            } else {
                clock->stop();
            }
        }

        // Autosave after every change to the game.
        if (screen == Screen::Playing && game.revision() != lastSavedRevision) {
            lastSavedRevision = game.revision();
            persist();
        }

        if (screen != Screen::Playing) {
            window.clear(theme::MENU_BG);
            const sf::Vector2f mouse = window.mapPixelToCoords(sf::Mouse::getPosition(window), gameView);
            if (screen == Screen::Menu) {
                menuScreen.draw(window, mouse, window.getSize());
            } else if (screen == Screen::Preferences) {
                preferencesScreen.draw(window, mouse, window.getSize());
            } else {
                timeControlScreen.draw(window, mouse, window.getSize());
            }
            if (confirmReplaceSave) {
                overlays.drawConfirm(window, window.getSize(), mouse, "Saved game found",
                                     "Starting a new game will replace your saved game.",
                                     "Cancel", "New Game");
            }
            window.display();
            continue;
        }

        window.clear(theme::BG);

        const bool flipping = flipAnim.active(frameNow);
        const bool sliding = slideAnim.active(frameNow);

        // A piece that is sliding in, or lifted by the mouse, is drawn on its
        // own, so its square is left empty here.
        std::vector<chess::Square> hidden = slideAnim.suppressed(frameNow);
        if (const auto dragged = inputHandler.dragSquare()) {
            hidden.push_back(*dragged);
        }

        // During a board turn the board is drawn narrower, around its own
        // centre, and darkened; pieces slides and drags are not drawn.
        if (flipping) {
            const float s = flipAnim.scale(frameNow);
            const float w = static_cast<float>(window.getSize().x);
            const float h = static_cast<float>(window.getSize().y);
            const float centreX = layout.boardOrigin.x + layout.boardSize / 2.f;
            sf::View squashed = gameView;
            squashed.setSize({w / s, h});
            squashed.setCenter({centreX - (centreX - w / 2.f) / s, h / 2.f});
            window.setView(squashed);
        }

        boardRenderer.drawBoard(
            window,
            layout,
            inputHandler.selectedSquare(),
            inputHandler.legalDestinations(),
            inputHandler.legalCaptures()
        );

        pieceRenderer.drawPieces(window, layout, hidden);

        if (flipping) {
            // The arrows turn with the board.
            arrowRenderer.draw(window, layout, inputHandler.arrows(), config.arrowTheme);
            const float k = (1.f - (flipAnim.scale(frameNow) - anim::FLIP_MIN_SCALE) /
                                   (1.f - anim::FLIP_MIN_SCALE)) * 90.f;
            if (k > 1.f) {
                sf::RectangleShape veil({layout.boardSize, layout.boardSize});
                veil.setPosition(layout.boardOrigin);
                veil.setFillColor(sf::Color(0, 0, 0, static_cast<std::uint8_t>(std::min(90.f, k))));
                window.draw(veil);
            }
            window.setView(gameView);
        } else if (sliding) {
            for (const anim::SlideItem &item: slideAnim.items()) {
                const anim::Point at = slideAnim.position(item, frameNow);
                pieceRenderer.drawPieceAt(window, layout, item.piece, {at.x, at.y});
            }
        }
        if (!flipping) {
            arrowRenderer.draw(window, layout, inputHandler.arrows(), config.arrowTheme);
        }

        // Each tray shows what its owner has captured. The side at the
        // bottom of the board owns the bottom tray.
        const chess::Color bottomOwner = layout.flipped ? chess::Color::BLACK : chess::Color::WHITE;
        trayRenderer.drawTrays(
            window,
            layout,
            ~bottomOwner,
            game.capturedBy(~bottomOwner),
            game.capturedBy(bottomOwner)
        );

        if (clock) {
            clockRenderer.draw(window, layout, *clock, bottomOwner);
        }

        // Rebuilt on any change (new move, undo, new game), not just a
        // different move count.
        if (game.revision() != lastRecordedRevision) {
            moveHistoryPanel.setMoves(game.moveText());
            lastRecordedRevision = game.revision();
        }

        moveHistoryPanel.drawPanel(
            window,
            layout,
            game.reviewPly(),
            window.mapPixelToCoords(sf::Mouse::getPosition(window), gameView)
        );

        if (!sliding) {
            promotionRenderer.drawPromotion(window, layout);
        }

        const sf::Vector2f mouse = window.mapPixelToCoords(sf::Mouse::getPosition(window), gameView);

        actionBar.draw(window, layout, mouse, {!game.isOver(), game.plyCount() > 0});

        // The piece being carried by the mouse is drawn above the board and the
        // buttons, below dialogs.
        if (!flipping) {
            if (const auto dragged = inputHandler.dragSquare()) {
                pieceRenderer.drawPieceAt(window, layout, game.board().at(*dragged),
                                          inputHandler.dragPosition());
            }
        }

        toast.draw(window, layout);

        // The result screen waits until the last piece has landed.
        if (!sliding) {
            gameOverRenderer.drawGameOver(window, layout, mouse);
        }

        switch (modal) {
            case Modal::ConfirmResign:
                overlays.drawConfirm(window, window.getSize(), mouse, "Are you sure?",
                                     std::string(sideName(game.board().sideToMove())) +
                                     " resigns, and the game is lost.",
                                     "Cancel", "Resign");
                break;
            case Modal::ConfirmDrawOffer:
                overlays.drawConfirm(window, window.getSize(), mouse, "Are you sure?",
                                     std::string(sideName(game.board().sideToMove())) +
                                     " offers a draw to " + sideName(~game.board().sideToMove()) + ".",
                                     "Cancel", "Offer Draw");
                break;
            case Modal::ConfirmDrawAccept:
                overlays.drawConfirm(window, window.getSize(), mouse, "Draw offered",
                                     std::string(sideName(~game.board().sideToMove())) +
                                     ", do you accept a draw?",
                                     "Decline", "Accept");
                break;
            case Modal::GameMenu:
                overlays.drawGameMenu(window, layout, window.getSize(), mouse, "Save & Quit", volume, draggingVolume);
                break;
            case Modal::None:
                break;
        }

        window.display();
    }

    return 0;
}
