#pragma once

#include "artifact.h"

#include <optional>
#include <vector>

namespace genshin {

struct ArtifactSet
{
    std::string name;
    std::string id;
    std::vector<Rarity> rarities;
    std::optional<std::string> one_pc_bonus;
    std::optional<std::string> two_pc_bonus;
    std::optional<std::string> four_pc_bonus;
};

} // namespace genshin

