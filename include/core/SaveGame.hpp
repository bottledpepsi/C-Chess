#pragma once

// The saved-game file: its text format and where it lives on disk.
// Free of SFML so it can be tested.

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

struct SavedGame {
    std::vector<std::string> moves;     // UCI, in order
    std::string timeControl = "none";   // a TimeControl key
    std::int64_t whiteMs = -1;          // time left, or -1 for "no clock"
    std::int64_t blackMs = -1;
};

// Text form, one "key=value" per line after a version header.
std::string serializeSave(const SavedGame &save);

// nullopt if the text is not a save file this version understands
// (wrong header, missing or malformed fields).
std::optional<SavedGame> parseSave(const std::string &text);

// Per-user folder for C-Chess data. The CCHESS_DATA_DIR environment
// variable overrides it (used by tests).
std::filesystem::path userDataDir();

std::filesystem::path savePath();

// Writes via a temporary file and a rename, so a crash cannot leave half a save.
bool writeSave(const SavedGame &save);

enum class ReadResult { Missing, Unreadable, Ok };

ReadResult readSave(SavedGame &out);

void deleteSave();
