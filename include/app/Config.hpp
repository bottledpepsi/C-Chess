#pragma once

#include <string>

// Minimal application configuration, loaded from a config.toml file
// sitting next to the executable. Only a small, flat subset of TOML
// is supported: "key = value" lines (ints, floats, bools, quoted
// strings), "#" comments, blank lines, and "[section]" headers which
// are parsed but otherwise ignored (all keys are looked up by their
// bare name regardless of section).
struct Config {
    unsigned int windowWidth = 852;
    unsigned int windowHeight = 766;
    bool startFullscreen = false;

    // One of: white_green (default), white_blue, white_red, colorblind_safe.
    std::string boardTheme = "white_green";

    // Colour of the right-click annotation arrows: blue (default), yellow,
    // green, white or black.
    std::string arrowTheme = "blue";

    // Sound volume, 0 (silent) to 100.
    unsigned int volume = 100;

    // False silences every sound effect without touching the volume.
    bool soundEnabled = true;

    // Pieces jump straight to their squares and the board turns without
    // animating (same as the Python game's "reduced motion").
    bool reducedMotion = false;

    // Two-player games turn the board after each move so the side to move is
    // at the bottom (as the Python game does). With this off the board only
    // turns when you press F.
    bool autoFlip = true;

    // Shown as the link at the bottom of the main menu.
    std::string websiteUrl = "https://bottledpepsi.github.io";

    // Rewrites the board_theme line of the config file (adding it if missing),
    // leaving everything else as it was. Returns false if the file could
    // not be written.
    static bool saveBoardTheme(const std::string &theme, const std::string &path = "config.toml");

    // Rewrites the arrow_theme line of the config file (adding it if missing).
    static bool saveArrowTheme(const std::string &theme, const std::string &path = "config.toml");

    // Rewrites the sound_enabled line of the config file (adding it if missing).
    static bool saveSoundEnabled(bool enabled, const std::string &path = "config.toml");

    // Rewrites the reduced_motion line of the config file (adding it if missing).
    static bool saveReducedMotion(bool reduced, const std::string &path = "config.toml");

    // Rewrites the volume line of the config file (adding it if missing).
    static bool saveVolume(unsigned int volume, const std::string &path = "config.toml");

    // Attempts to load config.toml from `path`. If the file can't be
    // opened, or a key is missing/malformed, the corresponding
    // field(s) keep their default value(s) above. Always returns a
    // usable Config.
    static Config load(const std::string &path = "config.toml");
};
