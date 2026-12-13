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

bool hasMatingMaterial(const chess::Board &board, chess::Color color) {
    using chess::PieceType;
    const chess::Color other = ~color;

    if (board.pieces(PieceType::PAWN, color) || board.pieces(PieceType::ROOK, color) ||
        board.pieces(PieceType::QUEEN, color)) {
        return true;
    }

    const int knights = board.pieces(PieceType::KNIGHT, color).count();
    const chess::Bitboard bishops = board.pieces(PieceType::BISHOP, color);
    const int bishopCount = bishops.count();

    if (knights == 0 && bishopCount == 0) {
        return false;  // bare king
    }

    const bool otherHasPieces = board.pieces(PieceType::PAWN, other) ||
                                board.pieces(PieceType::KNIGHT, other) ||
                                board.pieces(PieceType::BISHOP, other) ||
                                board.pieces(PieceType::ROOK, other) ||
                                board.pieces(PieceType::QUEEN, other);

    if (knights == 1 && bishopCount == 0) {
        // A lone knight can only help mate a king that is not alone.
        return otherHasPieces;
    }

    if (knights == 0) {
        // Bishops all on one colour cannot mate unless the opponent has
        // pawns, knights, or a bishop on the other colour to block with.
        chess::Bitboard copy = bishops;
        bool anyLight = false, anyDark = false;
        while (copy) {
            const chess::Square sq(copy.pop());
            (sq.is_light() ? anyLight : anyDark) = true;
        }
        if (anyLight && anyDark) {
            return true;  // two bishops on opposite colours can mate
        }
        if (board.pieces(PieceType::PAWN, other) || board.pieces(PieceType::KNIGHT, other)) {
            return true;
        }
        chess::Bitboard otherBishops = board.pieces(PieceType::BISHOP, other);
        while (otherBishops) {
            const chess::Square sq(otherBishops.pop());
            if (sq.is_light() != anyLight) {
                return true;  // opponent bishop on the opposite colour
            }
        }
        return false;
    }

    return true;  // two or more knights, or a knight with a bishop, and so on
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

std::vector<std::string> Game::uciMoves() const {
    std::vector<std::string> out;
    out.reserve(moves_.size());
    for (const chess::Move &move: moves_) {
        out.push_back(chess::uci::moveToUci(move));
    }
    return out;
}

bool Game::loadMoves(const std::vector<std::string> &uci) {
    auto squareFrom = [](const std::string &text, std::size_t at) -> std::optional<chess::Square> {
        const char file = text[at], rank = text[at + 1];
        if (file < 'a' || file > 'h' || rank < '1' || rank > '8') {
            return std::nullopt;
        }
        return chess::Square(chess::File(file - 'a'), chess::Rank(rank - '1'));
    };

    Game loaded;
    for (const std::string &text: uci) {
        if (text.size() != 4 && text.size() != 5) {
            return false;
        }
        const auto from = squareFrom(text, 0);
        const auto to = squareFrom(text, 2);
        if (!from || !to) {
            return false;
        }

        std::optional<chess::PieceType> promotion;
        if (text.size() == 5) {
            switch (text[4]) {
                case 'q': promotion = chess::PieceType::QUEEN; break;
                case 'r': promotion = chess::PieceType::ROOK; break;
                case 'b': promotion = chess::PieceType::BISHOP; break;
                case 'n': promotion = chess::PieceType::KNIGHT; break;
                default: return false;
            }
        }

        if (loaded.tryMove(*from, *to, promotion).status != MoveStatus::Played) {
            return false;
        }
        // A promotion letter on a move that is not a promotion is malformed.
        if (promotion.has_value() && loaded.moves_.back().typeOf() != chess::Move::PROMOTION) {
            return false;
        }
    }

    const std::size_t revision = revision_;
    *this = std::move(loaded);
    revision_ = revision + 1;
    return true;
}

bool Game::inCheck() const {
    return board_.inCheck();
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

bool Game::endOnTime(chess::Color flagged) {
    if (isOver()) {
        return false;
    }
    const chess::Color other = ~flagged;
    if (hasMatingMaterial(board_, other)) {
        forcedEnding_ = Ending::Timeout;
        forcedWinner_ = other;
    } else {
        forcedEnding_ = Ending::TimeoutDraw;
        forcedWinner_.reset();
    }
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
