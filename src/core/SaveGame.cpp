#include "../../include/core/SaveGame.hpp"

#include <cstdlib>
#include <fstream>
#include <sstream>
#include <system_error>

namespace {
    constexpr const char *HEADER = "C-Chess save v1";

    std::optional<std::int64_t> parseMs(const std::string &text) {
        if (text.empty() || text.size() > 12) return std::nullopt;
        std::size_t i = text[0] == '-' ? 1 : 0;
        if (i == text.size()) return std::nullopt;
        for (std::size_t k = i; k < text.size(); ++k) {
            if (text[k] < '0' || text[k] > '9') return std::nullopt;
        }
        const std::int64_t value = std::stoll(text);
        if (value < -1) return std::nullopt;
        return value;
    }
}

std::string serializeSave(const SavedGame &save) {
    std::ostringstream out;
    out << HEADER << '\n';
    out << "time_control=" << save.timeControl << '\n';
    out << "white_ms=" << save.whiteMs << '\n';
    out << "black_ms=" << save.blackMs << '\n';
    out << "moves=";
    for (std::size_t i = 0; i < save.moves.size(); ++i) {
        out << (i ? " " : "") << save.moves[i];
    }
    out << '\n';
    return out.str();
}

std::optional<SavedGame> parseSave(const std::string &text) {
    std::istringstream in(text);
    std::string line;
    if (!std::getline(in, line)) return std::nullopt;
    if (!line.empty() && line.back() == '\r') line.pop_back();
    if (line != HEADER) return std::nullopt;

    SavedGame save;
    bool sawMoves = false;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;
        const std::size_t eq = line.find('=');
        if (eq == std::string::npos) return std::nullopt;
        const std::string key = line.substr(0, eq);
        const std::string value = line.substr(eq + 1);

        if (key == "time_control") {
            if (value.empty() || value.size() > 16) return std::nullopt;
            save.timeControl = value;
        } else if (key == "white_ms" || key == "black_ms") {
            const auto ms = parseMs(value);
            if (!ms) return std::nullopt;
            (key == "white_ms" ? save.whiteMs : save.blackMs) = *ms;
        } else if (key == "moves") {
            sawMoves = true;
            std::istringstream tokens(value);
            std::string token;
            while (tokens >> token) {
                if (token.size() < 4 || token.size() > 5) return std::nullopt;
                save.moves.push_back(token);
            }
        }
        // Unknown keys are ignored so newer files still open.
    }
    if (!sawMoves) return std::nullopt;
    return save;
}

std::filesystem::path userDataDir() {
    if (const char *override_ = std::getenv("CCHESS_DATA_DIR")) {
        if (*override_) return override_;
    }
#if defined(_WIN32)
    if (const char *appdata = std::getenv("APPDATA")) {
        return std::filesystem::path(appdata) / "C-Chess";
    }
#elif defined(__APPLE__)
    if (const char *home = std::getenv("HOME")) {
        return std::filesystem::path(home) / "Library" / "Application Support" / "C-Chess";
    }
#else
    if (const char *xdg = std::getenv("XDG_DATA_HOME")) {
        if (*xdg) return std::filesystem::path(xdg) / "C-Chess";
    }
    if (const char *home = std::getenv("HOME")) {
        return std::filesystem::path(home) / ".local" / "share" / "C-Chess";
    }
#endif
    return std::filesystem::path("C-Chess-data");
}

std::filesystem::path savePath() {
    return userDataDir() / "savegame.txt";
}

bool writeSave(const SavedGame &save) {
    std::error_code ec;
    std::filesystem::create_directories(userDataDir(), ec);
    if (ec) return false;

    const std::filesystem::path target = savePath();
    std::filesystem::path temp = target;
    temp += ".tmp";
    {
        std::ofstream out(temp, std::ios::binary | std::ios::trunc);
        if (!out) return false;
        out << serializeSave(save);
        if (!out) return false;
    }
    std::filesystem::rename(temp, target, ec);  // replaces an existing save
    if (ec) {
        std::filesystem::remove(temp, ec);
        return false;
    }
    return true;
}

ReadResult readSave(SavedGame &out) {
    std::ifstream in(savePath(), std::ios::binary);
    if (!in) return ReadResult::Missing;
    std::ostringstream buffer;
    buffer << in.rdbuf();
    const auto parsed = parseSave(buffer.str());
    if (!parsed) return ReadResult::Unreadable;
    out = *parsed;
    return ReadResult::Ok;
}

void deleteSave() {
    std::error_code ec;
    std::filesystem::remove(savePath(), ec);
}
