#pragma once

#include <cstdint>
#include <expected>
#include <optional>
#include <span>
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

auto parse_args(std::span<const char* const> user_args) -> std::expected<Args, std::string>;
void print_help();

} // namespace genshin
