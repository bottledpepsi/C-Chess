#pragma once

#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>

#include <optional>
#include <string>
#include <vector>

#include "../chess/chess.hpp"
#include "../core/Game.hpp"
#include "../app/Config.hpp"
#include "../render/BoardLayout.hpp"

class InputHandler {
public:
    InputHandler(Game &game,
                 sf::RenderWindow &window,
                 sf::View &gameView,
                 const sf::SoundBuffer &moveSoundBuffer,
                 const sf::SoundBuffer &captureSoundBuffer,
                 Config config
    );

    void handleEvent(const sf::Event &event, const BoardLayout &layout);

    std::optional<chess::Square> selectedSquare() const;

    const std::vector<chess::Square> &legalDestinations() const;

    std::vector<chess::Square> legalCaptures() const;

    bool awaitingPromotionChoice() const;

    chess::Square promotionSquare() const;

    chess::Color promotionColor() const;

    void choosePromotion(chess::PieceType type);

    const chess::Board &board() const;

    bool isGameOver() const;

    chess::GameResult gameResult() const;

    chess::GameResultReason gameResultReason() const;

    const std::vector<std::string> &movesPlayed() const;

    // Drops the selected piece and any promotion prompt (used when the
    // position on screen changes under the player, e.g. entering review).
    void cancelSelection();

    // True while the board is shown from Black's side (toggled with F).
    bool boardFlipped() const;

    // Sound volume, 0..1, applied to every move sound.
    void setVolume(float volume);

    // Plays the move sound once (so a volume change can be heard).
    void previewSound();

    // Switches between windowed and fullscreen (F11). Also used by the menus.
    void toggleFullscreen();

private:
    Game &game_;
    sf::RenderWindow &window_;
    sf::View &gameView_;
    Config config_;

    sf::Sound moveSound_;
    sf::Sound captureSound_;

    std::optional<chess::Square> selected_;
    bool fullscreen_ = false;
    bool boardFlipped_ = false;

    std::vector<chess::Square> legalDestinations_;

    bool awaitingPromotion_ = false;
    chess::Square promotionFrom_;
    chess::Square promotionTo_;

    void handleMouseClick(sf::Vector2i pixelPos, const BoardLayout &layout);

    void handleKeyPress(sf::Keyboard::Key key);

    void attemptMove(chess::Square from, chess::Square to);

    void clearSelection();

    void stepReview(sf::Keyboard::Key key);

    void playMoveSound(bool capture);

    void selectSquare(chess::Square square);
};
