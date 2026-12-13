#include "../../include/core/SoundCue.hpp"

SoundCue cueForMove(const bool capture, const bool check, const Ending ending) {
    if (ending == Ending::Checkmate) {
        return SoundCue::Checkmate;
    }
    if (ending != Ending::None) {
        return SoundCue::Draw;
    }
    if (check) {
        return SoundCue::Check;
    }
    return capture ? SoundCue::Capture : SoundCue::Move;
}

SoundCue fallbackCue(const SoundCue cue) {
    switch (cue) {
        case SoundCue::Check:
        case SoundCue::Checkmate:
        case SoundCue::Draw:
            return SoundCue::Capture;
        case SoundCue::Capture:
        case SoundCue::Move:
            break;
    }
    return cue;
}
