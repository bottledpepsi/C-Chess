#pragma once

// Which sound a move should make. Free of SFML so it can be tested.

#include <cstddef>

#include "Game.hpp"

enum class SoundCue {
    Move,
    Capture,
    Check,
    Checkmate,
    Draw
};

constexpr std::size_t SOUND_CUE_COUNT = 5;

// The most specific cue for a move that was just played. A game-ending move
// wins over check, and check wins over a capture.
SoundCue cueForMove(bool capture, bool check, Ending ending);

// The cue to use when there is no sound file for `cue`. This is what the
// Python game does for check and for game-ending moves: it plays the capture
// sound. Move and Capture always have a sound, so they fall back to themselves.
SoundCue fallbackCue(SoundCue cue);
