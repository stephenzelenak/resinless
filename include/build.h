#pragma once

#include "genshin_types.h"

#include <expected>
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

} // namespace genshin

