#include "../../include/app/Config.hpp"

#include <algorithm>
#include <fstream>
#include <sstream>
#include <unordered_map>
#include <vector>

namespace {
    std::string trim(const std::string &s) {
        const auto begin = std::find_if_not(s.begin(), s.end(), [](unsigned char c) {
            return std::isspace(c);
        });
        const auto end = std::find_if_not(s.rbegin(), s.rend(), [](unsigned char c) {
            return std::isspace(c);
        }).base();

        if (begin >= end) {
            return "";
        }
        return {begin, end};
    }

    std::string stripComment(const std::string &line) {
        bool inQuotes = false;
        for (std::size_t i = 0; i < line.size(); ++i) {
            if (line[i] == '"') {
                inQuotes = !inQuotes;
            } else if (line[i] == '#' && !inQuotes) {
                return line.substr(0, i);
            }
        }
        return line;
    }

    std::string unquote(std::string value) {
        if (value.size() >= 2 && value.front() == '"' && value.back() == '"') {
            value = value.substr(1, value.size() - 2);
        }
        return value;
    }

    bool toBool(const std::string &value, bool fallback) {
        std::string lower = value;
        std::transform(lower.begin(), lower.end(), lower.begin(), [](unsigned char c) {
            return static_cast<char>(std::tolower(c));
        });

        if (lower == "true") return true;
        if (lower == "false") return false;
        return fallback;
    }

    unsigned int toUInt(const std::string &value, unsigned int fallback) {
        try {
            const int parsed = std::stoi(value);
            if (parsed < 0) {
                return fallback;
            }
            return static_cast<unsigned int>(parsed);
        } catch (...) {
            return fallback;
        }
    }
}

Config Config::load(const std::string &path) {
    Config config;

    std::ifstream file(path);
    if (!file.is_open()) {
        return config;
    }

    std::unordered_map<std::string, std::string> values;

    std::string rawLine;
    while (std::getline(file, rawLine)) {
        const std::string line = trim(stripComment(rawLine));

        if (line.empty() || line.front() == '[') {
            // Blank line, comment-only line, or a "[section]" header.
            // Sections are ignored; all keys are treated as flat.
            continue;
        }

        const std::size_t equalsPos = line.find('=');
        if (equalsPos == std::string::npos) {
            continue;
        }

        const std::string key = trim(line.substr(0, equalsPos));
        const std::string value = trim(line.substr(equalsPos + 1));

        if (key.empty() || value.empty()) {
            continue;
        }

        values[key] = unquote(value);
    }

    if (const auto it = values.find("width"); it != values.end()) {
        config.windowWidth = toUInt(it->second, config.windowWidth);
    }

    if (const auto it = values.find("height"); it != values.end()) {
        config.windowHeight = toUInt(it->second, config.windowHeight);
    }

    if (const auto it = values.find("fullscreen"); it != values.end()) {
        config.startFullscreen = toBool(it->second, config.startFullscreen);
    }

    if (const auto it = values.find("board_theme"); it != values.end()) {
        config.boardTheme = it->second;
    }

    if (const auto it = values.find("arrow_theme"); it != values.end()) {
        config.arrowTheme = it->second;
    }

    if (const auto it = values.find("reduced_motion"); it != values.end()) {
        config.reducedMotion = toBool(it->second, config.reducedMotion);
    }

    if (const auto it = values.find("auto_flip"); it != values.end()) {
        config.autoFlip = toBool(it->second, config.autoFlip);
    }

    if (const auto it = values.find("volume"); it != values.end()) {
        config.volume = std::min(toUInt(it->second, config.volume), 100u);
    }

    if (const auto it = values.find("sound_enabled"); it != values.end()) {
        config.soundEnabled = toBool(it->second, config.soundEnabled);
    }

    if (const auto it = values.find("website_url"); it != values.end()) {
        config.websiteUrl = it->second;
    }

    return config;
}

namespace {
    // Replaces the line for `key` in the config file with `key = value`, or
    // appends it under [section] when absent. Everything else is kept as is.
    bool saveSetting(const std::string &path, const std::string &section,
                     const std::string &key, const std::string &value) {
        std::vector<std::string> lines;
        {
            std::ifstream in(path);
            std::string line;
            while (std::getline(in, line)) {
                lines.push_back(line);
            }
        }

        const std::string replacement = key + " = " + value;
        bool replaced = false;
        for (std::string &line: lines) {
            const std::string text = trim(stripComment(line));
            const std::size_t eq = text.find('=');
            if (eq != std::string::npos && trim(text.substr(0, eq)) == key) {
                line = replacement;
                replaced = true;
            }
        }
        if (!replaced) {
            lines.push_back("");
            lines.push_back("[" + section + "]");
            lines.push_back(replacement);
        }

        std::ofstream out(path, std::ios::trunc);
        if (!out) {
            return false;
        }
        for (const std::string &line: lines) {
            out << line << '\n';
        }
        return static_cast<bool>(out);
    }
}

bool Config::saveBoardTheme(const std::string &theme, const std::string &path) {
    return saveSetting(path, "board", "board_theme", "\"" + theme + "\"");
}

bool Config::saveVolume(unsigned int volume, const std::string &path) {
    return saveSetting(path, "sound", "volume", std::to_string(std::min(volume, 100u)));
}

bool Config::saveSoundEnabled(bool enabled, const std::string &path) {
    return saveSetting(path, "sound", "sound_enabled", enabled ? "true" : "false");
}

bool Config::saveReducedMotion(bool reduced, const std::string &path) {
    return saveSetting(path, "motion", "reduced_motion", reduced ? "true" : "false");
}

bool Config::saveArrowTheme(const std::string &theme, const std::string &path) {
    return saveSetting(path, "board", "arrow_theme", "\"" + theme + "\"");
}
