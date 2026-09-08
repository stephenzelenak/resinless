#pragma once

#include "artifact.h"
#include "genshin_types.h"

#include <expected>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace genshin {

struct ArtifactSet
{
    std::string name;
    std::string id;
    std::vector<Rarity> rarities;
    std::optional<std::string> one_pc_bonus_text;
    std::optional<std::string> two_pc_bonus_text;
    std::optional<std::string> four_pc_bonus_text;
    std::optional<StatBlock> two_pc_stats;
};

auto load_artifact_sets() -> std::expected<std::vector<ArtifactSet>, std::string>;
std::expected<uint16_t, std::string> find_set_index(const std::vector<ArtifactSet>& sets, std::string_view set_id);

} // namespace genshin

