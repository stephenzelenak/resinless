#include "build.h"

#include "constants.h"
#include "genshin_types.h"
#include "json_loader.h"
#include "utils.h"

#include <filesystem>

namespace genshin {

auto load_builds() -> std::expected<std::vector<Build>, std::string>
{
    const std::filesystem::path build_json_path = DATA_DIR / "builds.json";

    std::expected<nlohmann::json, std::string> builds_json = load_json(build_json_path);
    if (!builds_json)
    {
        return std::unexpected(builds_json.error());
    }

    std::vector<Build> builds;
    for (const auto& build : builds_json.value()["builds"])
    {
        Build new_build = {.character_id = build["character_id"], .name = build["name"], .stat_weights = {}};
        for (const auto& [key, value] : build["stat_weights"].items())
        {
            new_build.stat_weights[stat_type_from_string(key)] = value;
        }
        builds.push_back(std::move(new_build));
    }

    return builds;
}

std::optional<Build> find_build_by_character_id(const std::vector<Build>& builds, const std::string& character_id)
{
    for (const auto& build : builds)
    {
        if (build.character_id == character_id)
            return build;
    }

    return std::nullopt;
}

} // namespace genshin

