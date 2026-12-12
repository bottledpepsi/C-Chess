#pragma once

// Timing for the piece slide and the board flip. The numbers and curves are
// the ones the Python game uses. Free of SFML so it can be tested: the
// caller passes in the current time in milliseconds.

#include <cstdint>
#include <optional>
#include <vector>

#include "../chess/chess.hpp"

namespace anim {
    inline constexpr std::int64_t SLIDE_MS = 120;
    inline constexpr std::int64_t FLIP_MS = 600;        // delay + squash, in total
    inline constexpr std::int64_t FLIP_DELAY_MS = 300;  // pause after the slide before the flip
    // The board narrows to this fraction of its width at the flip's midpoint.
    inline constexpr float FLIP_MIN_SCALE = 0.78f;

    struct Point {
        float x = 0.f;
        float y = 0.f;
    };

    // 0..1 -> 0..1, decelerating (the slide).
    float easeOut(float t);

    // Smoothstep: slow, fast, slow (the flip).
    float easeInOut(float t);

    struct SlideItem {
        Point start;           // screen pixels, centre of the piece
        Point end;
        chess::Piece piece;
        chess::Square suppress;   // the destination, hidden while the piece is in the air
    };

    // A batch of pieces sliding at once.
    class SlideAnimation {
    public:
        // Starts a slide. If a batch is already in flight the piece joins it
        // and shares its clock; otherwise a new batch begins now.
        void start(const SlideItem &item, std::int64_t nowMs);

        bool active(std::int64_t nowMs) const;

        const std::vector<SlideItem> &items() const;

        // Where `item` is right now (the end point once finished).
        Point position(const SlideItem &item, std::int64_t nowMs) const;

        // Squares whose resting piece must not be drawn while a slide is in flight.
        std::vector<chess::Square> suppressed(std::int64_t nowMs) const;

        void clear();

    private:
        std::vector<SlideItem> items_;
        std::int64_t startMs_ = 0;
    };

    // A board flip: wait, narrow, swap sides at the midpoint, widen.
    class FlipAnimation {
    public:
        // Arms a flip whose result is the absolute orientation `targetFlipped`
        // (true = Black at the bottom).
        void start(std::int64_t nowMs, bool targetFlipped);

        // Abandons a flip in flight.
        void cancel();

        // True from start() until the flip's 600 ms have passed.
        bool active(std::int64_t nowMs) const;

        // Horizontal scale of the board: 1 during the delay, dipping to
        // FLIP_MIN_SCALE at the midpoint and back to 1.
        float scale(std::int64_t nowMs) const;

        // Advance the flip. Returns the orientation to apply, if there is one
        // now: the target once at the midpoint, and again when the flip ends
        // so the final orientation is always right.
        std::optional<bool> update(std::int64_t nowMs);

    private:
        bool running_ = false;
        bool swapped_ = false;
        bool target_ = false;
        std::int64_t startMs_ = 0;
    };
}
