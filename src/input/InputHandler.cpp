#include "../../include/input/InputHandler.hpp"
#include "../../include/input/BoardCoords.hpp"

#include <algorithm>
#include <iostream>

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#endif

namespace {
    // Pixels the mouse must travel before a press becomes a drag. Below this a
    // press and release is an ordinary click.
    constexpr float DRAG_THRESHOLD_PX = 5.f;
}

InputHandler::InputHandler(Game &game,
                           sf::RenderWindow &window,
                           sf::View &gameView,
                           const sf::SoundBuffer &moveSoundBuffer,
                           const sf::SoundBuffer &captureSoundBuffer,
                           Config config
)
    : game_(game),
      window_(window),
      gameView_(gameView),
      config_(config),
      fullscreen_(config.startFullscreen) {
    cueSounds_[static_cast<std::size_t>(SoundCue::Move)].emplace(moveSoundBuffer);
    cueSounds_[static_cast<std::size_t>(SoundCue::Capture)].emplace(captureSoundBuffer);
    setVolume(static_cast<float>(config.volume) / 100.f);
    muted_ = !config.soundEnabled;
}

void InputHandler::setVolume(float volume) {
    volumePercent_ = std::min(1.f, std::max(0.f, volume)) * 100.f;
    for (auto &sound: cueSounds_) {
        if (sound) {
            sound->setVolume(volumePercent_);
        }
    }
}

void InputHandler::setCueSound(const SoundCue cue, const sf::SoundBuffer &buffer) {
    auto &slot = cueSounds_[static_cast<std::size_t>(cue)];
    slot.emplace(buffer);
    slot->setVolume(volumePercent_);
}

void InputHandler::previewSound() {
    playCue(SoundCue::Move);
}

void InputHandler::setMuted(const bool muted) {
    muted_ = muted;
}

void InputHandler::playCue(SoundCue cue) {
    if (muted_) {
        return;
    }
    // Cues with no sound of their own borrow another one's.
    while (!cueSounds_[static_cast<std::size_t>(cue)]) {
        cue = fallbackCue(cue);
    }
    cueSounds_[static_cast<std::size_t>(cue)]->play();
}

// Called right after a move was played, so the game already knows whether the
// move gave check or ended the game.
void InputHandler::playMoveSound(const MoveOutcome &outcome) {
    playCue(cueForMove(outcome.capture, game_.inCheck(), game_.ending()));
}

const std::vector<std::string> &InputHandler::movesPlayed() const {
    return game_.moveText();
}

void InputHandler::handleEvent(const sf::Event &event, const BoardLayout &layout) {
    if (event.is<sf::Event::Closed>()) {
        window_.close();
        return;
    }

    if (const auto *mouseButtonPressed = event.getIf<sf::Event::MouseButtonPressed>()) {
        if (mouseButtonPressed->button == sf::Mouse::Button::Left) {
            // Any click on the board wipes the arrows, even one that does nothing.
            const sf::Vector2f pos = window_.mapPixelToCoords(mouseButtonPressed->position, gameView_);
            if (BoardCoords::screenToSquare(pos, layout).is_valid()) {
                clearArrows();
            }
            handleMouseClick(mouseButtonPressed->position, layout);
        } else if (mouseButtonPressed->button == sf::Mouse::Button::Right) {
            const sf::Vector2f pos = window_.mapPixelToCoords(mouseButtonPressed->position, gameView_);
            const chess::Square square = BoardCoords::screenToSquare(pos, layout);
            arrowStart_ = square.is_valid() ? std::optional<chess::Square>(square) : std::nullopt;
        }
        return;
    }

    if (const auto *mouseMoved = event.getIf<sf::Event::MouseMoved>()) {
        updateDrag(window_.mapPixelToCoords(mouseMoved->position, gameView_));
        return;
    }

    if (const auto *mouseButtonReleased = event.getIf<sf::Event::MouseButtonReleased>()) {
        if (mouseButtonReleased->button == sf::Mouse::Button::Left) {
            completeDrag(window_.mapPixelToCoords(mouseButtonReleased->position, gameView_), layout);
        } else if (mouseButtonReleased->button == sf::Mouse::Button::Right && arrowStart_) {
            const sf::Vector2f pos = window_.mapPixelToCoords(mouseButtonReleased->position, gameView_);
            const chess::Square end = BoardCoords::screenToSquare(pos, layout);
            if (end.is_valid()) {
                arrows_.add(*arrowStart_, end);   // ignored if it ends where it began
            }
            arrowStart_.reset();
        }
        return;
    }

    if (const auto *keyPressed = event.getIf<sf::Event::KeyPressed>()) {
        handleKeyPress(keyPressed->code);
        return;
    }
}

const ArrowSet &InputHandler::arrows() const {
    return arrows_;
}

void InputHandler::clearArrows() {
    arrows_.clear();
    arrowStart_.reset();
}

void InputHandler::setOnMovePlayed(std::function<void(const MovePlayed &)> callback) {
    onMovePlayed_ = std::move(callback);
}

void InputHandler::setBoardLocked(bool locked) {
    boardLocked_ = locked;
}

void InputHandler::setBoardFlipped(bool flipped) {
    boardFlipped_ = flipped;
}

bool InputHandler::dragActive() const {
    return dragActive_;
}

bool InputHandler::dragPending() const {
    return dragPending_;
}

std::optional<chess::Square> InputHandler::dragSquare() const {
    if (dragActive_) {
        return dragSquare_;
    }
    return std::nullopt;
}

sf::Vector2f InputHandler::dragPosition() const {
    return dragPos_;
}

void InputHandler::cancelDrag() {
    dragPending_ = false;
    dragActive_ = false;
}

// A press on a piece only "arms" a drag; the piece stays put until the mouse
// has travelled DRAG_THRESHOLD_PX, so a plain click still just selects it.
void InputHandler::startDrag(const chess::Square square, const sf::Vector2f pos) {
    dragPending_ = true;
    dragActive_ = false;
    dragSquare_ = square;
    dragPos_ = pos;
    dragStart_ = pos;
}

void InputHandler::updateDrag(const sf::Vector2f pos) {
    if (!dragPending_) {
        return;
    }
    const float dx = pos.x - dragStart_.x;
    const float dy = pos.y - dragStart_.y;
    if (!dragActive_ && dx * dx + dy * dy >= DRAG_THRESHOLD_PX * DRAG_THRESHOLD_PX) {
        dragActive_ = true;
    }
    if (dragActive_) {
        dragPos_ = pos;
    }
}

// Letting go over a legal target plays the move. Letting go anywhere else
// cancels the drag and leaves the piece selected, so you can still click a
// target next.
void InputHandler::completeDrag(const sf::Vector2f pos, const BoardLayout &layout) {
    const bool wasActive = dragActive_;
    const chess::Square from = dragSquare_;
    cancelDrag();

    if (!wasActive || boardLocked_ || isGameOver() || game_.isReviewing() ||
        awaitingPromotion_ || !selected_.has_value() || selected_.value() != from) {
        return;
    }

    const chess::Square target = BoardCoords::screenToSquare(pos, layout);
    if (!target.is_valid()) {
        return;
    }
    for (const chess::Square &legal: legalDestinations_) {
        if (legal == target) {
            attemptMove(from, target, pos);
            return;
        }
    }
}

void InputHandler::notifyMovePlayed(const chess::Square from, const chess::Square to,
                                    const std::optional<sf::Vector2f> startPos) {
    if (onMovePlayed_) {
        onMovePlayed_({game_.board().at(to), from, to, startPos});
    }
}

std::optional<chess::Square> InputHandler::selectedSquare() const {
    return selected_;
}

const std::vector<chess::Square> &InputHandler::legalDestinations() const {
    return legalDestinations_;
}

std::vector<chess::Square> InputHandler::legalCaptures() const {
    std::vector<chess::Square> captures;

    for (const chess::Square &sq: legalDestinations_) {
        if (game_.board().at(sq) != chess::Piece::NONE) {
            captures.push_back(sq);
        }
    }

    return captures;
}

bool InputHandler::awaitingPromotionChoice() const {
    return awaitingPromotion_;
}

chess::Square InputHandler::promotionSquare() const {
    return promotionTo_;
}

chess::Color InputHandler::promotionColor() const {
    return game_.board().at(promotionFrom_).color();
}

const chess::Board &InputHandler::board() const {
    return game_.board();
}

bool InputHandler::isGameOver() const {
    return game_.isOver();
}

chess::GameResult InputHandler::gameResult() const {
    return game_.result();
}

chess::GameResultReason InputHandler::gameResultReason() const {
    return game_.resultReason();
}

void InputHandler::choosePromotion(chess::PieceType type) {
    if (!awaitingPromotion_) {
        return;
    }

    const MoveOutcome outcome = game_.tryMove(promotionFrom_, promotionTo_, type);
    if (outcome.status == MoveStatus::Played) {
        const chess::Square from = promotionFrom_;
        const chess::Square to = promotionTo_;
        playMoveSound(outcome);
        clearSelection();
        notifyMovePlayed(from, to, std::nullopt);
    }
}

void InputHandler::selectSquare(const chess::Square square) {
    selected_ = square;
    legalDestinations_ = game_.legalTargets(square);
}

void InputHandler::handleMouseClick(sf::Vector2i pixelPos, const BoardLayout &layout) {
    // A fresh press ends any earlier drag (for instance one whose release
    // was swallowed by a dialog).
    cancelDrag();

    if (isGameOver() || game_.isReviewing() || boardLocked_) {
        return;
    }

    if (awaitingPromotion_) {
        return;
    }

    const sf::Vector2f boardLocalPos = window_.mapPixelToCoords(pixelPos, gameView_);
    const chess::Square clicked = BoardCoords::screenToSquare(boardLocalPos, layout);

    // Clicks off the board do nothing.
    if (!clicked.is_valid()) {
        return;
    }

    const chess::Piece clickedPiece = game_.board().at(clicked);
    const bool ownPiece = clickedPiece != chess::Piece::NONE &&
                          clickedPiece.color() == game_.board().sideToMove();

    if (selected_.has_value()) {
        // A legal target plays the move.
        for (const chess::Square &legal: legalDestinations_) {
            if (legal == clicked) {
                attemptMove(selected_.value(), clicked);
                return;
            }
        }
        if (!ownPiece) {
            clearSelection();   // anywhere else puts the piece down
            return;
        }
    } else if (!ownPiece) {
        return;
    }

    // Own piece: select it (also when it is already selected), and arm a
    // drag so it can be carried to a target.
    selectSquare(clicked);
    startDrag(clicked, boardLocalPos);
}

void InputHandler::attemptMove(chess::Square from, chess::Square to,
                               const std::optional<sf::Vector2f> startPos) {
    const MoveOutcome outcome = game_.tryMove(from, to);

    switch (outcome.status) {
        case MoveStatus::Illegal:
            clearSelection();
            break;
        case MoveStatus::NeedsPromotion:
            awaitingPromotion_ = true;
            promotionFrom_ = from;
            promotionTo_ = to;
            break;
        case MoveStatus::Played:
            playMoveSound(outcome);
            clearSelection();
            notifyMovePlayed(from, to, startPos);
            break;
    }
}

void InputHandler::cancelSelection() {
    cancelDrag();
    clearSelection();
}

bool InputHandler::boardFlipped() const {
    return boardFlipped_;
}

void InputHandler::handleKeyPress(sf::Keyboard::Key key) {
    switch (key) {
        case sf::Keyboard::Key::N:
            game_.newGame();
            clearSelection();
            return;
        case sf::Keyboard::Key::U:
            game_.undo();
            clearSelection();
            return;
        case sf::Keyboard::Key::Left:
        case sf::Keyboard::Key::Right:
        case sf::Keyboard::Key::Home:
        case sf::Keyboard::Key::End:
        case sf::Keyboard::Key::Escape:
            stepReview(key);
            return;
        case sf::Keyboard::Key::F:
            // With auto-flip the board always faces the side to move.
            if (!config_.autoFlip) {
                boardFlipped_ = !boardFlipped_;
            }
            return;
        case sf::Keyboard::Key::F11:
            toggleFullscreen();
            return;
        default:
            return;
    }
}

void InputHandler::toggleFullscreen() {
    fullscreen_ = !fullscreen_;

    sf::ContextSettings settings;
    settings.antiAliasingLevel = 8;

    if (fullscreen_) {
        window_.create(
            sf::VideoMode::getDesktopMode(),
            "C-Chess",
            sf::Style::Default,
            sf::State::Fullscreen,
            settings
        );
    } else {
        window_.create(
            sf::VideoMode({config_.windowWidth, config_.windowHeight}),
            "C-Chess",
            sf::Style::Default,
            sf::State::Windowed,
            settings
        );
    }

    window_.setVerticalSyncEnabled(true);

    // Same debug dump used on startup (see logWindowInfo in App.cpp).
    const sf::Vector2u size = window_.getSize();
    const sf::VideoMode desktop = sf::VideoMode::getDesktopMode();
    const sf::ContextSettings ctx = window_.getSettings();
    std::cout << "[window] " << (fullscreen_ ? "fullscreen toggle" : "windowed toggle") << '\n'
              << "  size:          " << size.x << " x " << size.y << '\n'
              << "  desktop mode:  " << desktop.size.x << " x " << desktop.size.y
              << " (" << desktop.bitsPerPixel << " bpp)\n"
              << "  anti-aliasing: " << ctx.antiAliasingLevel << '\n'
              << "  vsync:         enabled (set after create)\n";
#if defined(_WIN32)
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

// Arrow keys walk through the game; End or Escape returns to the live position.
void InputHandler::stepReview(const sf::Keyboard::Key key) {
    const std::size_t total = game_.plyCount();
    const std::size_t current = game_.reviewPly().value_or(total);

    std::optional<std::size_t> target;

    switch (key) {
        case sf::Keyboard::Key::Left:
            target = current > 0 ? current - 1 : 0;
            break;
        case sf::Keyboard::Key::Right:
            target = current + 1;
            break;
        case sf::Keyboard::Key::Home:
            target = 0;
            break;
        default:
            target = std::nullopt; // End / Escape
            break;
    }

    if (total == 0) {
        return;
    }

    game_.setReviewPly(target);
    clearSelection();
}

void InputHandler::clearSelection() {
    selected_.reset();
    legalDestinations_.clear();
    awaitingPromotion_ = false;
    promotionFrom_ = chess::Square::NO_SQ;
    promotionTo_ = chess::Square::NO_SQ;
}

void InputHandler::updateDragFromMouse() {
    if (!dragPending_) {
        return;
    }
    // Poll the real current mouse position (works at full refresh rate)
    const sf::Vector2f pos = window_.mapPixelToCoords(
        sf::Mouse::getPosition(window_), gameView_);
    updateDrag(pos);   // re-uses existing logic (threshold + position)
}
