#pragma once

#include <array>
#include <cstdint>
#include <string>

namespace genshin {

enum class ArtifactSlot : uint8_t
{
    flower,
    feather,
    sands,
    goblet,
    circlet
};

enum class StatType : uint8_t
{
    hp_flat,
    atk_flat,
    def_flat,

    hp_percent,
    atk_percent,
    def_percent,

    elemental_mastery,
    energy_recharge,

    crit_rate,
    crit_dmg,

    healing_bonus,

    pyro_dmg,
    hydro_dmg,
    cryo_dmg,
    electro_dmg,
    anemo_dmg,
    geo_dmg,
    dendro_dmg,
    physical_dmg
};

enum class RollQuality : uint8_t
{
    low,
    mid_low,
    mid_high,
    high
};

enum class Rarity : uint8_t
{
    one_star = 1,
    two_star = 2,
    three_star = 3,
    four_star = 4,
    five_star = 5
};

struct Affix
{
    double value = 0.0;
    std::array<RollQuality, 6> rolls{};
    StatType stat = StatType::hp_flat;
    uint8_t roll_count = 0;
};

struct Artifact
{
    double main_stat_value = 0.0;
    std::array<Affix, 4> substats;
    std::string set_id;
    Rarity rarity = Rarity::five_star;
    ArtifactSlot slot = ArtifactSlot::flower;
    StatType main_stat = StatType::hp_flat;
    uint8_t level = 0;
    uint8_t substat_count = 0;
};

struct SubstatRoll
{
    double value;
    RollQuality quality;
};

Artifact generate_artifact(Rarity r);
StatType generate_main_stat(ArtifactSlot slot);
void roll_substat(Artifact& artifact);
void level_artifact_once(Artifact& artifact);
void level_artifact_to_20(Artifact& artifact);

std::string to_string(ArtifactSlot slot);
std::string to_string(StatType stat);
void print_artifact(const Artifact& artifact);

std::array<double, 4> get_substat_values(StatType stat);
SubstatRoll roll_substat_value(StatType stat);

} // namespace genshin

