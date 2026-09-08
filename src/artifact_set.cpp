#include "artifact_set.h"

#include "constants.h"
#include "genshin_types.h"
#include "json_loader.h"
#include "utils.h"

#include <format>

namespace genshin {

std::optional<std::string> get_optional_value_from_key(const nlohmann::json& json, const std::string& key)
{
    auto it = json.find(key);
    if (it != json.end() && !it->is_null())
    {
        return *it;
    }
    return std::nullopt;
}

auto load_artifact_sets() -> std::expected<std::vector<ArtifactSet>, std::string>
{
    const std::filesystem::path artifact_set_json_path = data_dir() / "artifact_sets.json";

    std::expected<nlohmann::json, std::string> artifact_sets_json = load_json(artifact_set_json_path);
    if (!artifact_sets_json)
    {
        return std::unexpected(artifact_sets_json.error());
    }

    std::vector<ArtifactSet> artifact_sets;
    for (const auto& artifact_set : artifact_sets_json.value()["artifact_sets"])
    {
        ArtifactSet new_artifact_set = {
            .name = artifact_set["name"],
            .id = artifact_set["id"],
            .rarities = artifact_set["rarity"],
            .one_pc_bonus_text = get_optional_value_from_key(artifact_set, "1pc_bonus"),
            .two_pc_bonus_text = get_optional_value_from_key(artifact_set, "2pc_bonus"),
            .four_pc_bonus_text = get_optional_value_from_key(artifact_set, "4pc_bonus"),
            .two_pc_stats = {},
        };
        if (artifact_set.contains("2pc_stats"))
        {
            StatBlock stats;
            for (const auto& [stat, value] : artifact_set["2pc_stats"].items())
            {
                stats[stat_type_from_string(stat)] = value;
            }
            new_artifact_set.two_pc_stats = stats;
        }
        artifact_sets.push_back(std::move(new_artifact_set));
    }

    return artifact_sets;
}

std::expected<uint16_t, std::string> find_set_index(const std::vector<ArtifactSet>& sets, std::string_view set_id)
{
    for (size_t i = 0; i < sets.size(); ++i)
    {
        if (set_id == sets[i].id)
        {
            return static_cast<uint16_t>(i);
        }
    }

    return std::unexpected(std::format("Set index not found for: {}", set_id));
}

} // namespace genshin

