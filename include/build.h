#pragma once

#include "genshin_types.h"

#include <expected>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace genshin {

struct Build
{
    std::string character_id;
    std::string name;
    std::vector<std::string> aliases;
    std::vector<std::string> tags;
    std::string weapon;
    std::string farm_set;
    std::vector<std::pair<std::string, int>> set_plan;
    StatBlock stat_weights;
};

auto load_builds() -> std::expected<std::vector<Build>, std::string>;
std::optional<Build> find_build(const std::vector<Build>& builds, std::string_view character_id, std::string_view name);

std::vector<Build> find_builds_by_tag(const std::vector<Build>& builds, std::string_view character_id,
                                      std::string_view tag);

} // namespace genshin

