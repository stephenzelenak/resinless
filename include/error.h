#pragma once

#include <expected>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>

#if __has_include(<stacktrace>)
#    include <stacktrace>
#endif

#if defined(__cpp_lib_stacktrace) && __cpp_lib_stacktrace >= 202011L
#    define RESINLESS_HAS_STACKTRACE 1
#else
#    define RESINLESS_HAS_STACKTRACE 0
#endif

namespace genshin {

class Error : public std::runtime_error
{
public:
    explicit Error(std::string_view message)
        : std::runtime_error(std::string(message))
#if RESINLESS_HAS_STACKTRACE
          ,
          stacktrace_(std::stacktrace::current(1))
#endif
    {}

#if RESINLESS_HAS_STACKTRACE
    [[nodiscard]] const std::stacktrace& trace() const noexcept
    {
        return stacktrace_;
    }
#endif

#if RESINLESS_HAS_STACKTRACE
private:
    std::stacktrace stacktrace_;
#endif
};

inline void ensure(bool condition, std::string_view message)
{
    if (!condition)
    {
        throw Error(std::string(message));
    }
}

template <typename T> T unwrap(std::expected<T, std::string> result, std::string_view context)
{
    if (!result)
    {
        throw Error(std::string(context) + ": " + result.error());
    }
    return std::move(*result);
}

template <typename T> T unwrap(std::optional<T> value, std::string_view context)
{
    if (!value)
    {
        throw Error(std::string(context));
    }
    return std::move(*value);
}

} // namespace genshin
