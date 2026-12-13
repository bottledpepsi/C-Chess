#pragma once

// Annotation arrows drawn on the board with the right mouse button. Free of
// SFML so the geometry can be tested.

#include <cstddef>
#include <utility>
#include <vector>

#include "../chess/chess.hpp"

// A point on the board measured in squares from its top-left corner as it is
// shown on screen. The middle of the top-left square is (0.5, 0.5).
struct ArrowPoint {
    float x;
    float y;
};

// The line an arrow follows from `from` to `to`. Knight-shaped arrows
// (one square one way, two the other) bend in an L so they trace the knight's
// path; every other arrow is a straight line of two points.
std::vector<ArrowPoint> arrowPath(chess::Square from, chess::Square to, bool flipped);

class ArrowSet {
public:
    using Arrow = std::pair<chess::Square, chess::Square>;

    // Ignores arrows that start and end on the same square or on no square.
    void add(chess::Square from, chess::Square to);

    void clear();

    bool empty() const;

    const std::vector<Arrow> &items() const;

    // Increases whenever the set changes, so a drawn copy can be reused.
    std::size_t revision() const;

private:
    std::vector<Arrow> arrows_;
    std::size_t revision_ = 0;
};
