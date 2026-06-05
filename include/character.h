#pragma once

#include "artifact.h"
#include "genshin_types.h"

#include <array>
#include <cstdint>
#include <expected>
#include <optional>
#include <string>
#include <vector>

namespace genshin {

struct AscensionStat
{
    StatType stat;
    double value = 0.0;
};

struct CharacterStats
{
    uint32_t max_hp = 0;
    uint32_t atk = 0;
    uint32_t def = 0;

    uint32_t elemental_mastery = 0;
    double energy_recharge = 0.0;

    double crit_rate = 0.0;
    double crit_dmg = 0.0;

    double healing_bonus = 0.0;

    double pyro_dmg = 0.0;
    double hydro_dmg = 0.0;
    double cryo_dmg = 0.0;
    double electro_dmg = 0.0;
    double anemo_dmg = 0.0;
    double geo_dmg = 0.0;
    double dendro_dmg = 0.0;
    double physical_dmg = 0.0;
};

struct Character
{
    std::string id;
    std::string name;
    Element element = Element::none;
    WeaponType weapon_type = WeaponType::none;
    Rarity rarity = Rarity::five_star;
    CharacterStats base_stats;
    AscensionStat ascension_stat;
    std::array<std::optional<Artifact>, 5> artifact_slots;
};

auto load_characters() -> std::expected<std::vector<Character>, std::string>;
void equip_artifact(Character& c, Artifact a);
Character calculate_total_stats(const Character& c);
std::optional<Character> find_character_by_id(const std::vector<Character>& characters, const std::string& name);
void print_character_stats(const Character& c);

} // namespace genshin

