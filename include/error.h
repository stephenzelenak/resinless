#pragma once

#include <expected>
#include <optional>
#include <stacktrace>
#include <stdexcept>
#include <string>
#include <string_view>

namespace genshin {

class Error : public std::runtime_error
{
public:
    explicit Error(std::string_view message)
        : std::runtime_error(std::string(message)), stacktrace_(std::stacktrace::current(1))
    {}

    [[nodiscard]] const std::stacktrace& trace() const noexcept
    {
        return stacktrace_;
    }

private:
    std::stacktrace stacktrace_;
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

