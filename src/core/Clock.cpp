#include "../../include/core/Clock.hpp"

#include <algorithm>
#include <cstdio>

Clock::Clock(std::int64_t initialMs, std::int64_t incrementMs)
    : whiteMs_(initialMs), blackMs_(initialMs), incrementMs_(incrementMs) {
}

std::optional<Clock> Clock::fromTimeControl(const TimeControl &tc) {
    if (!tc.timed()) {
        return std::nullopt;
    }
    return Clock(tc.initialMs, tc.incrementMs);
}

std::int64_t &Clock::timeOf(chess::Color color) {
    return color == chess::Color::WHITE ? whiteMs_ : blackMs_;
}

void Clock::tick(std::int64_t nowMs) {
    if (flagged_) {
        return;
    }
    if (!lastTickMs_) {
        lastTickMs_ = nowMs;
        return;
    }
    const std::int64_t elapsed = std::max<std::int64_t>(0, nowMs - *lastTickMs_);
    lastTickMs_ = nowMs;
    std::int64_t &time = timeOf(active_);
    time -= elapsed;
    if (time <= 0) {
        time = 0;
        flagged_ = active_;
    }
}

void Clock::stop() {
    lastTickMs_.reset();
}

void Clock::switchSide() {
    if (flagged_) {
        return;
    }
    timeOf(active_) += incrementMs_;
    active_ = ~active_;
    lastTickMs_.reset();
}

void Clock::setTimes(std::int64_t whiteMs, std::int64_t blackMs) {
    whiteMs_ = std::max<std::int64_t>(0, whiteMs);
    blackMs_ = std::max<std::int64_t>(0, blackMs);
    lastTickMs_.reset();
}

void Clock::setActive(chess::Color color) {
    active_ = color;
    lastTickMs_.reset();
}

chess::Color Clock::active() const {
    return active_;
}

std::int64_t Clock::remaining(chess::Color color) const {
    return std::max<std::int64_t>(0, color == chess::Color::WHITE ? whiteMs_ : blackMs_);
}

std::optional<chess::Color> Clock::flagged() const {
    return flagged_;
}

std::string Clock::format(std::int64_t ms) {
    ms = std::max<std::int64_t>(0, ms);
    char buffer[64];
    if (ms > 10 * 1000) {
        const std::int64_t total = ms / 1000;
        const std::int64_t hours = total / 3600;
        const std::int64_t minutes = (total % 3600) / 60;
        const std::int64_t seconds = total % 60;
        if (hours > 0) {
            std::snprintf(buffer, sizeof(buffer), "%lld:%02lld:%02lld",
                          static_cast<long long>(hours), static_cast<long long>(minutes),
                          static_cast<long long>(seconds));
        } else {
            std::snprintf(buffer, sizeof(buffer), "%lld:%02lld",
                          static_cast<long long>(minutes), static_cast<long long>(seconds));
        }
        return buffer;
    }
    const std::int64_t tenths = ms / 100;  // truncated, so it never shows 0.0 before flagging
    std::snprintf(buffer, sizeof(buffer), "%lld.%lld",
                  static_cast<long long>(tenths / 10), static_cast<long long>(tenths % 10));
    return buffer;
}
