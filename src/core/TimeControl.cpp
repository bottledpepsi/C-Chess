#include "../../include/core/TimeControl.hpp"

const std::vector<TimeControl> &timeControls() {
    static const std::vector<TimeControl> presets = {
        {"none", "No clock", "Untimed", 0, 0},
        {"1+0", "1+0", "Bullet", 60 * 1000, 0},
        {"3+2", "3+2", "Blitz", 180 * 1000, 2 * 1000},
        {"5+0", "5+0", "Blitz", 300 * 1000, 0},
        {"10+0", "10+0", "Rapid", 600 * 1000, 0},
        {"15+10", "15+10", "Rapid", 900 * 1000, 10 * 1000},
    };
    return presets;
}

const TimeControl *findTimeControl(const std::string &key) {
    for (const TimeControl &tc: timeControls()) {
        if (tc.key == key) {
            return &tc;
        }
    }
    return nullptr;
}
