#pragma once

#include "third_party/nlohmann/json.hpp"

#include <expected>
#include <filesystem>

namespace genshin {

struct Test
{
    std::filesystem::path data_dir;
};

auto load_json(const std::filesystem::path& path) -> std::expected<nlohmann::json, std::string>;
} // namespace genshin

