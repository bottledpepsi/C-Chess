#include "../../include/core/Pgn.hpp"

#include <cstdio>
#include <ctime>
#include <fstream>
#include <system_error>

#include "../../include/core/SaveGame.hpp"
#include "../../include/core/TimeControl.hpp"

namespace {
    std::string escapeTag(const std::string &value) {
        std::string out;
        for (const char c: value) {
            if (c == '"' || c == '\\') out += '\\';
            out += c;
        }
        return out;
    }

    void tag(std::string &out, const char *name, const std::string &value) {
        out += std::string("[") + name + " \"" + escapeTag(value) + "\"]\n";
    }

    std::string termination(Ending ending) {
        switch (ending) {
            case Ending::Timeout:
            case Ending::TimeoutDraw:
                return "time forfeit";
            case Ending::None:
                return "";
            default:
                return "normal";
        }
    }

    std::tm localTime(std::time_t t) {
        std::tm result{};
#if defined(_WIN32)
        localtime_s(&result, &t);
#else
        localtime_r(&t, &result);
#endif
        return result;
    }
}

std::string pgnResult(const Game &game) {
    if (!game.isOver()) return "*";
    if (const auto winner = game.winner()) {
        return *winner == chess::Color::WHITE ? "1-0" : "0-1";
    }
    return "1/2-1/2";
}

std::string buildPgn(const Game &game, const PgnInfo &info) {
    std::string out;
    const std::string result = pgnResult(game);

    tag(out, "Event", info.event);
    tag(out, "Site", info.site);
    tag(out, "Date", info.date);
    tag(out, "Round", "-");
    tag(out, "White", info.white);
    tag(out, "Black", info.black);
    tag(out, "Result", result);

    if (const TimeControl *tc = findTimeControl(info.timeControl); tc && tc->timed()) {
        tag(out, "TimeControl",
            std::to_string(tc->initialMs / 1000) +
            (tc->incrementMs > 0 ? "+" + std::to_string(tc->incrementMs / 1000) : ""));
    } else {
        tag(out, "TimeControl", "-");
    }
    if (const std::string why = termination(game.ending()); !why.empty()) {
        tag(out, "Termination", why);
    }
    out += "\n";

    // Movetext, wrapped by whole tokens so no line passes 80 columns.
    std::string line;
    auto put = [&](const std::string &token) {
        if (!line.empty() && line.size() + 1 + token.size() > 80) {
            out += line + "\n";
            line.clear();
        }
        if (!line.empty()) line += ' ';
        line += token;
    };

    const auto &moves = game.moveText();
    for (std::size_t i = 0; i < moves.size(); ++i) {
        if (i % 2 == 0) put(std::to_string(i / 2 + 1) + ".");
        put(moves[i]);
    }
    put(result);
    out += line + "\n";
    return out;
}

std::string todayPgnDate() {
    const std::tm t = localTime(std::time(nullptr));
    char buffer[64];
    std::snprintf(buffer, sizeof(buffer), "%04d.%02d.%02d", t.tm_year + 1900, t.tm_mon + 1, t.tm_mday);
    return buffer;
}

std::optional<std::filesystem::path> writePgnFile(const std::string &pgn) {
    const std::filesystem::path dir = userDataDir() / "pgn";
    std::error_code ec;
    std::filesystem::create_directories(dir, ec);
    if (ec) return std::nullopt;

    const std::tm t = localTime(std::time(nullptr));
    char stamp[96];
    std::snprintf(stamp, sizeof(stamp), "game-%04d%02d%02d-%02d%02d%02d",
                  t.tm_year + 1900, t.tm_mon + 1, t.tm_mday, t.tm_hour, t.tm_min, t.tm_sec);

    // Two exports in the same second get -2, -3, ... rather than overwriting.
    std::filesystem::path path = dir / (std::string(stamp) + ".pgn");
    for (int n = 2; std::filesystem::exists(path, ec); ++n) {
        path = dir / (std::string(stamp) + "-" + std::to_string(n) + ".pgn");
    }

    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    if (!out) return std::nullopt;
    out << pgn;
    if (!out) return std::nullopt;
    return path;
}
