#pragma once

#include "genshin_types.h"

#include <expected>
#include <optional>
#include <string>
#include <vector>

namespace genshin {

struct Build
{
    std::string character_id;
    std::string name;
    StatBlock stat_weights;
};

auto load_builds() -> std::expected<std::vector<Build>, std::string>;
std::optional<Build> find_build_by_character_id(const std::vector<Build>& builds, const std::string& character_id);

} // namespace genshin

