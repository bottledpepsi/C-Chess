#include "../../include/input/InputHandler.hpp"
#include "../../include/input/BoardCoords.hpp"

#include <algorithm>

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
      moveSound_(moveSoundBuffer),
      captureSound_(captureSoundBuffer),
      fullscreen_(config.startFullscreen) {
    setVolume(static_cast<float>(config.volume) / 100.f);
}

void InputHandler::setVolume(float volume) {
    const float percent = std::min(1.f, std::max(0.f, volume)) * 100.f;
    moveSound_.setVolume(percent);
    captureSound_.setVolume(percent);
}

void InputHandler::previewSound() {
    moveSound_.play();
}

void InputHandler::playMoveSound(const bool capture) {
    if (capture) {
        captureSound_.play();
    } else {
        moveSound_.play();
    }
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
            handleMouseClick(mouseButtonPressed->position, layout);
        }
        return;
    }

    if (const auto *keyPressed = event.getIf<sf::Event::KeyPressed>()) {
        handleKeyPress(keyPressed->code);
        return;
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
        playMoveSound(outcome.capture);
        clearSelection();
    }
}

void InputHandler::selectSquare(const chess::Square square) {
    selected_ = square;
    legalDestinations_ = game_.legalTargets(square);
}

void InputHandler::handleMouseClick(sf::Vector2i pixelPos, const BoardLayout &layout) {
    if (isGameOver() || game_.isReviewing()) {
        return;
    }

    if (awaitingPromotion_) {
        return;
    }

    const sf::Vector2f boardLocalPos = window_.mapPixelToCoords(pixelPos, gameView_);
    const chess::Square clicked = BoardCoords::screenToSquare(boardLocalPos, layout);

    if (!clicked.is_valid()) {
        clearSelection();
        return;
    }

    if (!selected_.has_value()) {
        const chess::Piece piece = game_.board().at(clicked);

        if (piece == chess::Piece::NONE || piece.color() != game_.board().sideToMove()) {
            return;
        }

        selectSquare(clicked);
        return;
    }

    if (clicked == selected_.value()) {
        clearSelection();
        return;
    }

    const chess::Piece clickedPiece = game_.board().at(clicked);
    if (clickedPiece != chess::Piece::NONE && clickedPiece.color() == game_.board().sideToMove()) {
        selectSquare(clicked);
        return;
    }

    attemptMove(selected_.value(), clicked);
}

void InputHandler::attemptMove(chess::Square from, chess::Square to) {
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
            playMoveSound(outcome.capture);
            clearSelection();
            break;
    }
}

void InputHandler::cancelSelection() {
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
            boardFlipped_ = !boardFlipped_;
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
