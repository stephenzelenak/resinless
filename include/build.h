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
    std::vector<std::string> aliases;
    std::vector<std::string> tags;
    std::string weapon;
    std::string farm_set;
    StatBlock stat_weights;
};

auto load_builds() -> std::expected<std::vector<Build>, std::string>;
std::optional<Build> find_build(const std::vector<Build>& builds, const std::string& character_id,
                                const std::string& name);

std::vector<Build> find_builds_by_tag(const std::vector<Build>& builds, const std::string& character_id,
                                      const std::string& tag);

} // namespace genshin

