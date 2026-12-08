#include "../../include/input/InputHandler.hpp"
#include "../../include/input/BoardCoords.hpp"

#include <cctype>

namespace {
    chess::Square clickTarget(const chess::Board &board, const chess::Move &move) {
        if (move.typeOf() != chess::Move::CASTLING) {
            return move.to();
        }
        const bool kingSide = move.to() > move.from();
        return chess::Square::castling_king_square(kingSide, board.sideToMove());
    }
}

InputHandler::InputHandler(chess::Board &board,
    sf::RenderWindow &window,
    sf::View &gameView,
    const sf::SoundBuffer &moveSoundBuffer,
    const sf::SoundBuffer &captureSoundBuffer,
    Config config
    )
    : board_(board),
      window_(window),
      gameView_(gameView),
      config_(config),
      moveSound_(moveSoundBuffer),
      captureSound_(captureSoundBuffer),
      fullscreen_(config.startFullscreen) {

}

void InputHandler::playMoveSound(const chess::Move &move) {
    const bool isCapture = board_.isCapture(move);

    if (isCapture) {
        captureSound_.play();
    } else {
        moveSound_.play();
    }
}

void InputHandler::recordMove(const chess::Move &move) {
    // Plain from-to algebraic form (e.g. "e2e4"). Captured squares are
    // read from the board before the move is applied, so call this
    // before board_.makeMove().
    const bool isCapture = board_.isCapture(move);

    std::string text = static_cast<std::string>(move.from()) + static_cast<std::string>(move.to());

    if (isCapture) {
        text += "x";
    }

    if (move.typeOf() == chess::Move::PROMOTION) {
        const char promotionLetter = static_cast<std::string>(move.promotionType())[0];
        text += '=';
        text += static_cast<char>(std::toupper(static_cast<unsigned char>(promotionLetter)));
    }

    movesPlayed_.push_back(text);
}

const std::vector<std::string> &InputHandler::movesPlayed() const {
    return movesPlayed_;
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
        if (board_.at(sq) != chess::Piece::NONE) {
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
    return board_.at(promotionFrom_).color();
}

const chess::Board &InputHandler::board() const {
    return board_;
}

bool InputHandler::isGameOver() const {
    return gameOverState_.second != chess::GameResult::NONE;
}

chess::GameResult InputHandler::gameResult() const {
    return gameOverState_.second;
}

chess::GameResultReason InputHandler::gameResultReason() const {
    return gameOverState_.first;
}

void InputHandler::refreshGameOverState() {
    gameOverState_ = board_.isGameOver();
}

void InputHandler::choosePromotion(chess::PieceType type) {
    if (!awaitingPromotion_) {
        return;
    }

    for (const chess::Move &move: candidateMoves_) {
        if (move.from() == promotionFrom_ &&
            move.to() == promotionTo_ &&
            move.typeOf() == chess::Move::PROMOTION &&
            move.promotionType() == type) {
            playMoveSound(move);
            recordMove(move);
            board_.makeMove(move);
            refreshGameOverState();
            clearSelection();
            return;
        }
    }
}

void InputHandler::handleMouseClick(sf::Vector2i pixelPos, const BoardLayout &layout) {
    if (isGameOver()) {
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
        const chess::Piece piece = board_.at(clicked);

        if (piece == chess::Piece::NONE || piece.color() != board_.sideToMove()) {
            return;
        }

        chess::Movelist allLegalMoves;
        chess::movegen::legalmoves(allLegalMoves, board_);

        candidateMoves_.clear();
        legalDestinations_.clear();

        for (const chess::Move &move: allLegalMoves) {
            if (move.from() == clicked) {
                candidateMoves_.add(move);
                legalDestinations_.push_back(clickTarget(board_, move));
            }
        }

        selected_ = clicked;
        return;
    }

    if (clicked == selected_.value()) {
        clearSelection();
        return;
    }

    const chess::Piece clickedPiece = board_.at(clicked);
    if (clickedPiece != chess::Piece::NONE && clickedPiece.color() == board_.sideToMove()) {
        chess::Movelist allLegalMoves;
        chess::movegen::legalmoves(allLegalMoves, board_);

        candidateMoves_.clear();
        legalDestinations_.clear();

        for (const chess::Move &move: allLegalMoves) {
            if (move.from() == clicked) {
                candidateMoves_.add(move);
                legalDestinations_.push_back(clickTarget(board_, move));
            }
        }

        selected_ = clicked;
        return;
    }

    attemptMove(selected_.value(), clicked);
}

void InputHandler::attemptMove(chess::Square from, chess::Square to) {
    std::vector<const chess::Move *> matches;

    for (const chess::Move &move: candidateMoves_) {
        if (move.from() == from && clickTarget(board_, move) == to) {
            matches.push_back(&move);
        }
    }

    if (matches.empty()) {
        clearSelection();
        return;
    }

    if (matches.size() == 1) {
        playMoveSound(*matches.front());
        recordMove(*matches.front());
        board_.makeMove(*matches.front());
        refreshGameOverState();
        clearSelection();
        return;
    }

    awaitingPromotion_ = true;
    promotionFrom_ = from;
    promotionTo_ = to;
}

void InputHandler::handleKeyPress(sf::Keyboard::Key key) {
    if (key != sf::Keyboard::Key::F11) {
        return;
    }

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

void InputHandler::clearSelection() {
    selected_.reset();
    candidateMoves_.clear();
    legalDestinations_.clear();
    awaitingPromotion_ = false;
    promotionFrom_ = chess::Square::NO_SQ;
    promotionTo_ = chess::Square::NO_SQ;
}
