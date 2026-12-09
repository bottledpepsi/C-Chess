#include "../../include/core/Game.hpp"

#include <algorithm>
#include <cctype>

namespace {
    // The library stores castling as "king takes own rook"; the player clicks
    // the king's destination square instead.
    chess::Square clickTarget(const chess::Board &board, const chess::Move &move) {
        if (move.typeOf() != chess::Move::CASTLING) {
            return move.to();
        }
        const bool kingSide = move.to() > move.from();
        return chess::Square::castling_king_square(kingSide, board.sideToMove());
    }
}

const chess::Board &Game::board() const {
    return board_;
}

std::vector<chess::Square> Game::legalTargets(chess::Square from) const {
    std::vector<chess::Square> targets;
    if (isOver()) {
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
    if (isOver()) {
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

    // Everything below reads the board before the move is applied.
    const bool capture = board_.isCapture(*chosen);
    moveText_.push_back(describe(*chosen));
    board_.makeMove(*chosen);
    result_ = board_.isGameOver();

    return {MoveStatus::Played, capture};
}

bool Game::isOver() const {
    return result_.second != chess::GameResult::NONE;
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

std::string Game::describe(const chess::Move &move) const {
    std::string text = static_cast<std::string>(move.from()) +
                       static_cast<std::string>(clickTarget(board_, move));

    if (board_.isCapture(move)) {
        text += "x";
    }

    if (move.typeOf() == chess::Move::PROMOTION) {
        const char letter = static_cast<std::string>(move.promotionType())[0];
        text += '=';
        text += static_cast<char>(std::toupper(static_cast<unsigned char>(letter)));
    }

    return text;
}
