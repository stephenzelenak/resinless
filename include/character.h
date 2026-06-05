#pragma once

#include "artifact.h"

#include <array>
#include <cstdint>
#include <optional>
#include <string>

namespace genshin {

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
    std::string name;
    CharacterStats base_stats;
    std::array<std::optional<Artifact>, 5> artifact_slots;
};

void equip_artifact(Character& c, Artifact a);
Character calculate_total_stats(const Character& c);
void print_character_stats(const Character& c);

} // namespace genshin

