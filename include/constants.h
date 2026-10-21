#pragma once

#include "error.h"
#include "szlib.h"

#include <filesystem>

namespace genshin {

namespace detail {
inline std::filesystem::path env_path(const char* var)
{
    const char* value = getenv(var);
    if (sz_is_null_or_empty(value))
    {
        throw Error(std::string(var) + " is not set");
    }
    return value;
}
} // namespace detail

inline std::filesystem::path data_dir()
{
#if defined(SZ_DEBUG)
    return RESINLESS_SOURCE_DATA_DIR;
#elif SZ_PLATFORM_APPLE
    return detail::env_path("HOME") / "Library/Application Support/resinless";
#elif SZ_PLATFORM_WINDOWS
    return detail::env_path("LOCALAPPDATA") / "resinless";
#elif SZ_PLATFORM_LINUX || SZ_PLATFORM_FREEBSD
    const char* xdg = getenv("XDG_DATA_HOME");
    if (!sz_is_null_or_empty(xdg))
    {
        return std::filesystem::path(xdg) / "resinless";
    }
    return detail::env_path("HOME") / ".local/share/resinless";
#else
#    error Unsupported platform
#endif
}
} // namespace genshin
