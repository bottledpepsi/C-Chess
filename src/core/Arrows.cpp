#include "../../include/core/Arrows.hpp"

#include <cstdlib>

namespace {
    ArrowPoint centreOf(const chess::Square square, const bool flipped) {
        const int file = square.file();
        const int rank = square.rank();
        const int column = flipped ? 7 - file : file;
        const int row = flipped ? rank : 7 - rank;
        return {static_cast<float>(column) + 0.5f, static_cast<float>(row) + 0.5f};
    }
}

std::vector<ArrowPoint> arrowPath(const chess::Square from, const chess::Square to, const bool flipped) {
    const ArrowPoint start = centreOf(from, flipped);
    const ArrowPoint end = centreOf(to, flipped);

    const int files = std::abs(static_cast<int>(to.file()) - static_cast<int>(from.file()));
    const int ranks = std::abs(static_cast<int>(to.rank()) - static_cast<int>(from.rank()));
    const bool knight = (files == 1 && ranks == 2) || (files == 2 && ranks == 1);
    if (knight) {
        // Along the longer side first, then across.
        const ArrowPoint corner = ranks > files ? ArrowPoint{start.x, end.y} : ArrowPoint{end.x, start.y};
        return {start, corner, end};
    }
    return {start, end};
}

void ArrowSet::add(const chess::Square from, const chess::Square to) {
    if (!from.is_valid() || !to.is_valid() || from == to) {
        return;
    }
    arrows_.emplace_back(from, to);
    ++revision_;
}

void ArrowSet::clear() {
    if (!arrows_.empty()) {
        arrows_.clear();
        ++revision_;
    }
}

bool ArrowSet::empty() const {
    return arrows_.empty();
}

const std::vector<ArrowSet::Arrow> &ArrowSet::items() const {
    return arrows_;
}

std::size_t ArrowSet::revision() const {
    return revision_;
}
