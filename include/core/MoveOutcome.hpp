#pragma once

// What happened when a move was attempted through Game::tryMove().
enum class MoveStatus {
    Illegal, // nothing happened
    NeedsPromotion, // the move is a promotion; call again with a piece
    Played // the move was made
};

struct MoveOutcome {
    MoveStatus status = MoveStatus::Illegal;
    bool capture = false; // valid when status == Played; callers pick the sound from it
};
