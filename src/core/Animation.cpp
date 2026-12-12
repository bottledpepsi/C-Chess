#include "../../include/core/Animation.hpp"

#include <algorithm>

namespace anim {
    float easeOut(float t) {
        t = std::clamp(t, 0.f, 1.f);
        return 1.f - (1.f - t) * (1.f - t);
    }

    float easeInOut(float t) {
        t = std::clamp(t, 0.f, 1.f);
        return t * t * (3.f - 2.f * t);
    }

    void SlideAnimation::start(const SlideItem &item, std::int64_t nowMs) {
        if (!active(nowMs)) {
            items_.clear();
            startMs_ = nowMs;
        }
        items_.push_back(item);
    }

    bool SlideAnimation::active(std::int64_t nowMs) const {
        return !items_.empty() && (nowMs - startMs_) < SLIDE_MS;
    }

    const std::vector<SlideItem> &SlideAnimation::items() const {
        return items_;
    }

    Point SlideAnimation::position(const SlideItem &item, std::int64_t nowMs) const {
        const float t = static_cast<float>(nowMs - startMs_) / static_cast<float>(SLIDE_MS);
        const float eased = easeOut(t);
        return {item.start.x + (item.end.x - item.start.x) * eased,
                item.start.y + (item.end.y - item.start.y) * eased};
    }

    std::vector<chess::Square> SlideAnimation::suppressed(std::int64_t nowMs) const {
        std::vector<chess::Square> out;
        if (active(nowMs)) {
            for (const SlideItem &item: items_) {
                out.push_back(item.suppress);
            }
        }
        return out;
    }

    void SlideAnimation::clear() {
        items_.clear();
    }

    void FlipAnimation::start(std::int64_t nowMs, bool targetFlipped) {
        running_ = true;
        swapped_ = false;
        target_ = targetFlipped;
        startMs_ = nowMs;
    }

    void FlipAnimation::cancel() {
        running_ = false;
        swapped_ = false;
    }

    bool FlipAnimation::active(std::int64_t nowMs) const {
        return running_ && (nowMs - startMs_) < FLIP_MS;
    }

    float FlipAnimation::scale(std::int64_t nowMs) const {
        if (!running_) {
            return 1.f;
        }
        const std::int64_t elapsed = nowMs - startMs_;
        if (elapsed < FLIP_DELAY_MS || elapsed >= FLIP_MS) {
            return 1.f;
        }
        const float t = static_cast<float>(elapsed - FLIP_DELAY_MS) /
                        static_cast<float>(FLIP_MS - FLIP_DELAY_MS);
        if (t < 0.5f) {
            return 1.f - (1.f - FLIP_MIN_SCALE) * easeInOut(t * 2.f);
        }
        return FLIP_MIN_SCALE + (1.f - FLIP_MIN_SCALE) * easeInOut((t - 0.5f) * 2.f);
    }

    std::optional<bool> FlipAnimation::update(std::int64_t nowMs) {
        if (!running_) {
            return std::nullopt;
        }
        if (active(nowMs)) {
            const std::int64_t elapsed = nowMs - startMs_;
            const bool pastMidpoint =
                    elapsed >= FLIP_DELAY_MS &&
                    static_cast<float>(elapsed - FLIP_DELAY_MS) /
                    static_cast<float>(FLIP_MS - FLIP_DELAY_MS) >= 0.5f;
            if (pastMidpoint && !swapped_) {
                swapped_ = true;
                return target_;
            }
            return std::nullopt;
        }
        running_ = false;
        swapped_ = false;
        return target_;
    }
}
