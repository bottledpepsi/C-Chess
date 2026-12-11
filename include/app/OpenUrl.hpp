#pragma once

#include <string>

// Opens `url` in the user's default browser. Only plain http(s) links made
// of ordinary URL characters are accepted; anything else returns false and
// does nothing.
bool openUrl(const std::string &url);

// True if openUrl would accept `url`.
bool isSafeWebUrl(const std::string &url);
