#pragma once

// PGN export. Free of SFML so it can be tested.

#include <filesystem>
#include <optional>
#include <string>

#include "Game.hpp"

struct PgnInfo {
    std::string event = "C-Chess game";
    std::string site = "C-Chess";
    std::string date = "????.??.??";   // YYYY.MM.DD
    std::string white = "White";
    std::string black = "Black";
    std::string timeControl;           // a TimeControl key; empty or "none" = untimed
};

// "1-0", "0-1", "1/2-1/2", or "*" while the game is unfinished. The result
// comes from how the game really ended, so resignations, agreed draws and
// time losses are recorded properly.
std::string pgnResult(const Game &game);

// Seven-tag roster plus TimeControl and Termination where they apply, then
// numbered SAN moves wrapped at 80 columns, then the result.
std::string buildPgn(const Game &game, const PgnInfo &info);

// Today's date as YYYY.MM.DD in local time.
std::string todayPgnDate();

// Writes the PGN into <user data dir>/pgn/ with a timestamped name and
// returns the path, or nullopt if the file could not be written.
std::optional<std::filesystem::path> writePgnFile(const std::string &pgn);
