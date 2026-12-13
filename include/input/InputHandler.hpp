#pragma once

#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>

#include <array>
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "../chess/chess.hpp"
#include "../core/Arrows.hpp"
#include "../core/Game.hpp"
#include "../core/SoundCue.hpp"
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

    // Reported after every move a player makes, by click or by drag, so the
    // screen can animate it.
    struct MovePlayed {
        chess::Piece piece;                  // what now stands on `to` (the promoted piece after a promotion)
        chess::Square from;
        chess::Square to;                    // where the piece is clicked to: the king's square for castling
        std::optional<sf::Vector2f> startPos;   // where a dragged piece was let go (screen pixels)
    };

    void setOnMovePlayed(std::function<void(const MovePlayed &)> callback);

    void handleEvent(const sf::Event &event, const BoardLayout &layout);

    // While locked (a piece is sliding or the board is turning) pressing the
    // board does nothing, as in the Python game.
    void setBoardLocked(bool locked);

    // Drag and drop: a piece is "lifted" once the mouse has moved a few
    // pixels from where it was pressed.
    bool dragActive() const;

    bool dragPending() const;

    // The square the lifted piece came from; empty unless a piece is lifted.
    std::optional<chess::Square> dragSquare() const;

    // Where the lifted piece is drawn: the mouse position, in screen pixels.
    sf::Vector2f dragPosition() const;

    void cancelDrag();

    // Sets which side is at the bottom (the board turn calls this).
    void setBoardFlipped(bool flipped);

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

    // The annotation arrows drawn with the right mouse button. A left click on
    // the board clears them.
    const ArrowSet &arrows() const;

    void clearArrows();

    // Silences every sound effect (the Preferences "Sound Effects" switch).
    void setMuted(bool muted);

    // Supplies a dedicated sound for Check, Checkmate or Draw. Without one,
    // that cue plays the capture sound, as in the Python game.
    void setCueSound(SoundCue cue, const sf::SoundBuffer &buffer);

    // Switches between windowed and fullscreen (F11). Also used by the menus.
    void toggleFullscreen();

    // Call every frame while the left button is held.
    void updateDragFromMouse();

private:
    Game &game_;
    sf::RenderWindow &window_;
    sf::View &gameView_;
    Config config_;

    // One slot per SoundCue. Move and Capture are always filled; the others
    // only if a sound file for them was supplied (see setCueSound).
    std::array<std::optional<sf::Sound>, SOUND_CUE_COUNT> cueSounds_;
    float volumePercent_ = 100.f;
    bool muted_ = false;

    ArrowSet arrows_;
    std::optional<chess::Square> arrowStart_;   // where the right button went down

    std::optional<chess::Square> selected_;
    bool fullscreen_ = false;
    bool boardFlipped_ = false;

    std::vector<chess::Square> legalDestinations_;

    std::function<void(const MovePlayed &)> onMovePlayed_;
    bool boardLocked_ = false;

    bool dragPending_ = false;
    bool dragActive_ = false;
    chess::Square dragSquare_;
    sf::Vector2f dragPos_;
    sf::Vector2f dragStart_;

    void startDrag(chess::Square square, sf::Vector2f pos);

    void updateDrag(sf::Vector2f pos);

    void completeDrag(sf::Vector2f pos, const BoardLayout &layout);

    void notifyMovePlayed(chess::Square from, chess::Square to, std::optional<sf::Vector2f> startPos);

    bool awaitingPromotion_ = false;
    chess::Square promotionFrom_;
    chess::Square promotionTo_;

    void handleMouseClick(sf::Vector2i pixelPos, const BoardLayout &layout);

    void handleKeyPress(sf::Keyboard::Key key);

    void attemptMove(chess::Square from, chess::Square to,
                     std::optional<sf::Vector2f> startPos = std::nullopt);

    void clearSelection();

    void stepReview(sf::Keyboard::Key key);

    void playCue(SoundCue cue);

    void playMoveSound(const MoveOutcome &outcome);

    void selectSquare(chess::Square square);
};
