#pragma once

#include <cstdint>
#include <expected>
#include <optional>
#include <string>

namespace genshin {

struct Args
{
    std::string character_id;
    std::string build_name;
    size_t runs = 0;
    std::optional<std::string> weapon_override;
    std::optional<uint32_t> seed;
};

auto parse_args(int argc, char* argv[]) -> std::expected<Args, std::string>;

} // namespace genshin

