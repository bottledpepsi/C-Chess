#pragma once

// Game rules and state. Deliberately free of SFML so it can be unit tested:
// this folder may include chess.hpp and the standard library only.

#include <cstddef>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "../chess/chess.hpp"
#include "MoveOutcome.hpp"

// How a finished game ended. The first six come from the board itself; the
// rest are decided by the players or the clock.
enum class Ending {
    None,
    Checkmate,
    Stalemate,
    InsufficientMaterial,
    ThreefoldRepetition,
    FiftyMoveRule,
    Resignation,
    DrawAgreement,
    Timeout,           // a player ran out of time and the opponent could still mate
    TimeoutDraw        // a player ran out of time but the opponent cannot mate
};

// True if `color` could still deliver checkmate in `board` with the
// material on it. Used to decide whether running out of time loses the game
// or only draws it: a flag fall against a bare king, or a lone minor piece,
// is a draw.
bool hasMatingMaterial(const chess::Board &board, chess::Color color);

class Game {
public:
    const chess::Board &board() const;

    // Squares the player should click to move the piece on `from`.
    // Castling is reported as the king's destination (g1/c1), not the rook.
    std::vector<chess::Square> legalTargets(chess::Square from) const;

    // Plays the move from -> to (as clicked). Promotions return
    // NeedsPromotion until `promotion` is supplied.
    MoveOutcome tryMove(chess::Square from, chess::Square to,
                        std::optional<chess::PieceType> promotion = std::nullopt);

    // Starts again from the standard position.
    void newGame();

    // Takes back the last move. Returns false if there is none.
    bool undo();

    // ---- Review: looking back at earlier positions -------------------------
    // While reviewing, displayBoard() shows the position after `reviewPly()`
    // moves and no moves can be played. Setting a ply at or past the number
    // of moves played (or std::nullopt) returns to the live game.
    std::size_t plyCount() const;

    std::optional<std::size_t> reviewPly() const;

    bool isReviewing() const;

    void setReviewPly(std::optional<std::size_t> ply);

    // The position to draw: the live board, or the reviewed one.
    const chess::Board &displayBoard() const;

    // From/to squares of the move leading to the displayed position. Castling
    // is reported as the king's own move (e1 -> g1).
    std::optional<std::pair<chess::Square, chess::Square>> displayedLastMove() const;

    // Increases whenever the position or move list changes, so callers can
    // tell when to refresh anything built from them.
    std::size_t revision() const;

    // Pieces `capturer` has taken so far, in the order they were taken.
    std::vector<chess::Piece> capturedBy(chess::Color capturer) const;

    // True if the side to move is in check.
    bool inCheck() const;

    bool isOver() const;

    chess::GameResult result() const;

    chess::GameResultReason resultReason() const;

    // The moves played so far in UCI form ("e2e4", "e7e8q"; castling as the
    // king's move, "e1g1"). This is what gets saved.
    std::vector<std::string> uciMoves() const;

    // Replaces the game with the one made by playing `uci` from the start.
    // Returns false, leaving the game untouched, if any entry is malformed or
    // illegal in its position, or comes after the game has already ended.
    bool loadMoves(const std::vector<std::string> &uci);

    // How the game ended (Ending::None while it is still going).
    Ending ending() const;

    // The winner of a finished game; std::nullopt for a draw or an unfinished game.
    std::optional<chess::Color> winner() const;

    // `loser` gives up. Does nothing if the game is already over.
    bool resign(chess::Color loser);

    // Both players agree to a draw. Does nothing if the game is already over.
    bool agreeDraw();

    // `flagged` ran out of time. The opponent wins if they still have
    // material to mate with, otherwise the game is drawn. Does nothing if the
    // game is already over.
    bool endOnTime(chess::Color flagged);

    // One entry per move played in standard algebraic notation (SAN),
    // e.g. "e4", "Nf3", "exd5", "O-O", "e8=Q+", "Qh5#".
    const std::vector<std::string> &moveText() const;

private:
    chess::Board board_;
    std::size_t revision_ = 0;
    std::optional<std::size_t> reviewPly_;
    chess::Board reviewBoard_;
    std::vector<chess::Move> moves_;        // kept alongside the text: undo and saving need the moves
    std::vector<chess::Piece> captured_;    // per move: the piece it took, or Piece::NONE
    std::vector<std::string> moveText_;
    // Set when the game is ended by a player (resignation, agreed draw)
    // rather than by the position on the board.
    std::optional<Ending> forcedEnding_;
    std::optional<chess::Color> forcedWinner_;
    std::pair<chess::GameResultReason, chess::GameResult> result_ =
            {chess::GameResultReason::NONE, chess::GameResult::NONE};
};
