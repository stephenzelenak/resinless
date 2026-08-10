#include "weapon.h"

#include "constants.h"
#include "json_loader.h"
#include "utils.h"

namespace genshin {

auto load_weapons() -> std::expected<std::vector<Weapon>, std::string>
{
    const std::filesystem::path weapon_json_path = data_dir() / "weapons.json";

    std::expected<nlohmann::json, std::string> weapons_json = load_json(weapon_json_path);
    if (!weapons_json)
    {
        return std::unexpected(weapons_json.error());
    }

    std::vector<Weapon> weapons;
    for (const auto& weapon : weapons_json.value()["weapons"])
    {
        Weapon new_weapon = {
            .name = weapon["name"],
            .id = weapon["id"],
            .type = weapon_type_from_string(weapon["type"]),
            .rarity = weapon["rarity"],
            .secondary_stat =
                weapon["secondary_stat"].is_null() ? StatType::none : stat_type_from_string(weapon["secondary_stat"]),
            .base_atk = weapon["base_atk"],
            .secondary_stat_value =
                weapon["secondary_stat_value"].is_null() ? 0.0 : weapon["secondary_stat_value"].get<double>(),
        };
        weapons.push_back(std::move(new_weapon));
    }

    return weapons;
}

std::optional<Weapon> find_weapon_by_id(const std::vector<Weapon>& weapons, const std::string& weapon_id)
{
    for (const auto& weapon : weapons)
    {
        if (weapon.id == weapon_id)
        {
            return weapon;
        }
    }

    return std::nullopt;
}

} // namespace genshin

