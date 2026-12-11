#pragma once

// A two-sided chess clock with increment. No threads: the caller feeds it
// the current time once per frame. Free of SFML so it can be tested.

#include <cstdint>
#include <optional>
#include <string>

#include "../chess/chess.hpp"
#include "TimeControl.hpp"

class Clock {
public:
    Clock(std::int64_t initialMs, std::int64_t incrementMs);

    // nullopt for an untimed control.
    static std::optional<Clock> fromTimeControl(const TimeControl &tc);

    // Takes the time since the last call off the side to move. The first
    // call after construction, switchSide() or stop() only starts timing.
    void tick(std::int64_t nowMs);

    // Forget the last tick: call every frame the clock should not run
    // (dialogs open, game over) so the gap is not charged to anyone.
    void stop();

    // Adds the increment to the side that just moved, then hands over.
    void switchSide();

    void setTimes(std::int64_t whiteMs, std::int64_t blackMs);

    void setActive(chess::Color color);

    chess::Color active() const;

    std::int64_t remaining(chess::Color color) const;

    std::optional<chess::Color> flagged() const;

    // "1:05:30", "4:07", or "9.4" at ten seconds and below.
    static std::string format(std::int64_t ms);

private:
    std::int64_t whiteMs_;
    std::int64_t blackMs_;
    std::int64_t incrementMs_;
    chess::Color active_ = chess::Color::WHITE;
    std::optional<std::int64_t> lastTickMs_;
    std::optional<chess::Color> flagged_;

    std::int64_t &timeOf(chess::Color color);
};
