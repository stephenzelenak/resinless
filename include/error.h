#pragma once

#include <expected>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>

namespace genshin {

class Error : public std::runtime_error
{
public:
    using std::runtime_error::runtime_error;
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

