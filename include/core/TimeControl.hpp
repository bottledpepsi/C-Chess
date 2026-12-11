#pragma once

// Time-control presets. Free of SFML so the clock logic can be tested.

#include <cstdint>
#include <string>
#include <vector>

struct TimeControl {
    std::string key;       // "none", "5+0", "3+2" ...
    std::string label;     // text on the picker card
    std::string sublabel;  // "Blitz", "Rapid" ...
    std::int64_t initialMs = 0;
    std::int64_t incrementMs = 0;

    bool timed() const { return initialMs > 0; }
};

// The six presets, in picker order (same as the Python game).
const std::vector<TimeControl> &timeControls();

// nullptr if `key` is not a preset.
const TimeControl *findTimeControl(const std::string &key);
