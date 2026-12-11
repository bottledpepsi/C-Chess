#include "../../include/app/OpenUrl.hpp"

#include <cstdlib>

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <shellapi.h>
#endif

bool isSafeWebUrl(const std::string &url) {
    const bool http = url.rfind("http://", 0) == 0;
    const bool https = url.rfind("https://", 0) == 0;
    if ((!http && !https) || url.size() > 2048) {
        return false;
    }
    // Letters, digits and URL punctuation only: no quotes, spaces, backticks,
    // backslashes, semicolons, pipes or other shell characters.
    for (const char c: url) {
        const bool ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
                        std::string("-._~:/?#[]@!$()*+,=%&").find(c) != std::string::npos;
        if (!ok) {
            return false;
        }
    }
    return true;
}

bool openUrl(const std::string &url) {
    if (!isSafeWebUrl(url)) {
        return false;
    }
#if defined(_WIN32)
    return reinterpret_cast<INT_PTR>(ShellExecuteA(nullptr, "open", url.c_str(), nullptr, nullptr, SW_SHOWNORMAL)) > 32;
#elif defined(__APPLE__)
    return std::system(("open '" + url + "' >/dev/null 2>&1 &").c_str()) == 0;
#else
    return std::system(("xdg-open '" + url + "' >/dev/null 2>&1 &").c_str()) == 0;
#endif
}
