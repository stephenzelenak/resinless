#include "build.h"

#include "constants.h"
#include "genshin_types.h"
#include "json_loader.h"
#include "utils.h"

#include <algorithm>
#include <filesystem>

namespace genshin {

auto load_builds() -> std::expected<std::vector<Build>, std::string>
{
    const std::filesystem::path build_json_path = data_dir() / "builds.json";

    std::expected<nlohmann::json, std::string> builds_json = load_json(build_json_path);
    if (!builds_json)
    {
        return std::unexpected(builds_json.error());
    }

    std::vector<Build> builds;
    for (const auto& build : builds_json.value()["builds"])
    {
        Build new_build = {.character_id = build["character_id"],
                           .name = build["name"],
                           .aliases = {},
                           .tags = {},
                           .weapon = build["weapon"],
                           .farm_set = build["farm_set"],
                           .set_plan = {},
                           .stat_weights = {}};

        if (build.contains("aliases"))
        {
            for (const auto& alias : build["aliases"].items())
            {
                if (!alias.value().empty())
                {
                    new_build.aliases.push_back(alias.value());
                }
            }
        }
        if (build.contains("tags"))
        {
            for (const auto& tag : build["tags"].items())
            {
                if (!tag.value().empty())
                {
                    new_build.tags.push_back(tag.value());
                }
            }
        }
        if (build.contains("set_plan"))
        {
            for (const auto& [key, value] : build["set_plan"].items())
            {
                std::pair<std::string, int> entry = {};
                entry.first = key;
                entry.second = value;
                new_build.set_plan.push_back(entry);
            }
        }
        for (const auto& [key, value] : build["stat_weights"].items())
        {
            new_build.stat_weights[stat_type_from_string(key)] = value;
        }

        builds.push_back(std::move(new_build));
    }

    return builds;
}

std::optional<Build> find_build(const std::vector<Build>& builds, std::string_view character_id, std::string_view name)
{
    for (const auto& build : builds)
    {
        if (character_id != build.character_id)
        {
            continue;
        }
        if (name == build.name || std::ranges::find(build.aliases, name) != build.aliases.end())
        {
            return build;
        }
    }

    return std::nullopt;
}

std::vector<Build> find_builds_by_tag(const std::vector<Build>& builds, std::string_view character_id,
                                      std::string_view tag)
{
    std::vector<Build> matches;
    for (const auto& build : builds)
    {
        if (character_id != build.character_id)
        {
            continue;
        }
        if (std::ranges::find(build.tags, tag) != build.tags.end())
        {
            matches.push_back(build);
        }
    }

    return matches;
}

} // namespace genshin

