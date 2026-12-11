#include "../../include/core/Game.hpp"

#include <algorithm>

namespace {
    // The library stores castling as "king takes own rook"; the player clicks
    // the king's destination square instead.
    chess::Square clickTargetFor(const chess::Move &move, const chess::Color mover) {
        if (move.typeOf() != chess::Move::CASTLING) {
            return move.to();
        }
        const bool kingSide = move.to() > move.from();
        return chess::Square::castling_king_square(kingSide, mover);
    }

    chess::Square clickTarget(const chess::Board &board, const chess::Move &move) {
        return clickTargetFor(move, board.sideToMove());
    }
}

namespace {
    // The piece `move` takes, read before the move is made.
    chess::Piece capturedPiece(const chess::Board &board, const chess::Move &move) {
        if (!board.isCapture(move)) {
            return chess::Piece::NONE;
        }
        if (move.typeOf() == chess::Move::ENPASSANT) {
            // The taken pawn is not on the destination square.
            return chess::Piece(chess::PieceType::PAWN, ~board.sideToMove());
        }
        return board.at(move.to());
    }
}

const chess::Board &Game::board() const {
    return board_;
}

std::vector<chess::Square> Game::legalTargets(chess::Square from) const {
    std::vector<chess::Square> targets;
    if (isOver() || isReviewing()) {
        return targets;
    }

    chess::Movelist moves;
    chess::movegen::legalmoves(moves, board_);

    for (const chess::Move &move: moves) {
        if (move.from() != from) {
            continue;
        }
        const chess::Square target = clickTarget(board_, move);
        // A promotion appears four times with the same target.
        if (std::find(targets.begin(), targets.end(), target) == targets.end()) {
            targets.push_back(target);
        }
    }

    return targets;
}

MoveOutcome Game::tryMove(chess::Square from, chess::Square to,
                          std::optional<chess::PieceType> promotion) {
    if (isOver() || isReviewing()) {
        return {};
    }

    chess::Movelist moves;
    chess::movegen::legalmoves(moves, board_);

    std::vector<chess::Move> matches;
    for (const chess::Move &move: moves) {
        if (move.from() == from && clickTarget(board_, move) == to) {
            matches.push_back(move);
        }
    }

    if (matches.empty()) {
        return {};
    }

    const chess::Move *chosen = nullptr;

    if (matches.front().typeOf() == chess::Move::PROMOTION) {
        if (!promotion.has_value()) {
            return {MoveStatus::NeedsPromotion, false};
        }
        for (const chess::Move &move: matches) {
            if (move.promotionType() == *promotion) {
                chosen = &move;
                break;
            }
        }
        if (chosen == nullptr) {
            return {};
        }
    } else {
        chosen = &matches.front();
    }

    // SAN depends on the position, so it is built before the move is made.
    const bool capture = board_.isCapture(*chosen);
    moveText_.push_back(chess::uci::moveToSan(board_, *chosen));
    moves_.push_back(*chosen);
    captured_.push_back(capturedPiece(board_, *chosen));
    board_.makeMove(*chosen);
    result_ = board_.isGameOver();
    ++revision_;
    reviewPly_.reset();

    return {MoveStatus::Played, capture};
}

void Game::newGame() {
    board_ = chess::Board();
    moves_.clear();
    captured_.clear();
    moveText_.clear();
    result_ = {chess::GameResultReason::NONE, chess::GameResult::NONE};
    forcedEnding_.reset();
    forcedWinner_.reset();
    reviewPly_.reset();
    ++revision_;
}

bool Game::undo() {
    if (moves_.empty()) {
        return false;
    }

    board_.unmakeMove(moves_.back());
    moves_.pop_back();
    captured_.pop_back();
    moveText_.pop_back();
    // A finished game becomes playable again; recomputing also covers the
    // rare case where the earlier position was itself a draw by repetition.
    result_ = board_.isGameOver();
    forcedEnding_.reset();
    forcedWinner_.reset();
    reviewPly_.reset();
    ++revision_;
    return true;
}

std::size_t Game::plyCount() const {
    return moves_.size();
}

std::optional<std::size_t> Game::reviewPly() const {
    return reviewPly_;
}

bool Game::isReviewing() const {
    return reviewPly_.has_value();
}

void Game::setReviewPly(const std::optional<std::size_t> ply) {
    if (!ply.has_value() || *ply >= moves_.size()) {
        reviewPly_.reset();
        return;
    }

    reviewPly_ = *ply;
    reviewBoard_ = chess::Board();
    for (std::size_t i = 0; i < *ply; ++i) {
        reviewBoard_.makeMove(moves_[i]);
    }
}

const chess::Board &Game::displayBoard() const {
    return reviewPly_.has_value() ? reviewBoard_ : board_;
}

std::optional<std::pair<chess::Square, chess::Square>> Game::displayedLastMove() const {
    const std::size_t ply = reviewPly_.value_or(moves_.size());
    if (ply == 0) {
        return std::nullopt;
    }

    const chess::Move &move = moves_[ply - 1];
    const chess::Color mover = (ply - 1) % 2 == 0 ? chess::Color::WHITE : chess::Color::BLACK;
    return std::make_pair(move.from(), clickTargetFor(move, mover));
}

std::size_t Game::revision() const {
    return revision_;
}

std::vector<chess::Piece> Game::capturedBy(const chess::Color capturer) const {
    std::vector<chess::Piece> pieces;

    // The game starts from the standard position, so White made every
    // even-numbered move (0, 2, 4, ...).
    for (std::size_t ply = 0; ply < captured_.size(); ++ply) {
        const chess::Color mover = ply % 2 == 0 ? chess::Color::WHITE : chess::Color::BLACK;
        if (mover == capturer && captured_[ply] != chess::Piece::NONE) {
            pieces.push_back(captured_[ply]);
        }
    }

    return pieces;
}

bool Game::isOver() const {
    return forcedEnding_.has_value() || result_.second != chess::GameResult::NONE;
}

Ending Game::ending() const {
    if (forcedEnding_) {
        return *forcedEnding_;
    }
    switch (result_.first) {
        case chess::GameResultReason::CHECKMATE:
            return Ending::Checkmate;
        case chess::GameResultReason::STALEMATE:
            return Ending::Stalemate;
        case chess::GameResultReason::INSUFFICIENT_MATERIAL:
            return Ending::InsufficientMaterial;
        case chess::GameResultReason::THREEFOLD_REPETITION:
            return Ending::ThreefoldRepetition;
        case chess::GameResultReason::FIFTY_MOVE_RULE:
            return Ending::FiftyMoveRule;
        default:
            return Ending::None;
    }
}

std::optional<chess::Color> Game::winner() const {
    if (forcedEnding_) {
        return forcedWinner_;
    }
    if (result_.first == chess::GameResultReason::CHECKMATE) {
        // The side to move is the one that has been mated.
        return ~board_.sideToMove();
    }
    return std::nullopt;
}

bool Game::resign(chess::Color loser) {
    if (isOver()) {
        return false;
    }
    forcedEnding_ = Ending::Resignation;
    forcedWinner_ = ~loser;
    reviewPly_.reset();
    ++revision_;
    return true;
}

bool Game::agreeDraw() {
    if (isOver()) {
        return false;
    }
    forcedEnding_ = Ending::DrawAgreement;
    forcedWinner_.reset();
    reviewPly_.reset();
    ++revision_;
    return true;
}

chess::GameResult Game::result() const {
    return result_.second;
}

chess::GameResultReason Game::resultReason() const {
    return result_.first;
}

const std::vector<std::string> &Game::moveText() const {
    return moveText_;
}
