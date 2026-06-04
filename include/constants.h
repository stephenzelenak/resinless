#pragma once

#include "szlib.h"

#include <filesystem>

namespace genshin {

inline std::filesystem::path data_dir()
{
#ifdef SZ_DEBUG
    return "resources";
#elif SZ_PLATFORM_MACOS
    return std::filesystem::path(getenv("HOME")) / "Library/Application Support/resinless";
#elif SZ_PLATFORM_WINDOWS
    return std::filesystem::path(getenv("LOCALAPPDATA")) / "resinless";
#elif SZ_PLATFORM_LINUX
    const char* xdg = getenv("XDG_DATA_HOME");
    if (!sz_is_null_or_empty(xdg))
    {
        return std::filesystem::path(xdg) / "resinless";
    }
    return std::filesystem::path(getenv("HOME")) / ".local/share/resinless";
#else
#    error Unsupported platform
#endif

#define DATA_DIR data_dir()
}
} // namespace genshin

