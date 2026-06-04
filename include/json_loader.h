#pragma once

#include "third_party/nlohmann/json.hpp"

#include <expected>
#include <filesystem>

namespace genshin {

auto load_json(const std::filesystem::path& path) -> std::expected<nlohmann::json, std::string>;

} // namespace genshin

