#pragma once

#include "genshin_types.h"

#include <expected>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace genshin {

struct Weapon
{
    std::string name;
    std::string id;
    WeaponType type = WeaponType::sword;
    Rarity rarity = Rarity::five_star;
    StatType secondary_stat = StatType::none;
    double base_atk = 0.0;
    double secondary_stat_value = 0.0;
};

auto load_weapons() -> std::expected<std::vector<Weapon>, std::string>;
std::optional<Weapon> find_weapon_by_id(const std::vector<Weapon>& weapons, std::string_view weapon_id);

} // namespace genshin

