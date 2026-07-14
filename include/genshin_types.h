#pragma once

#include <array>
#include <cstdint>
#include <cstdlib>

namespace genshin {

enum class Rarity : uint8_t
{
    one_star = 1,
    two_star = 2,
    three_star = 3,
    four_star = 4,
    five_star = 5
};

enum class Element : uint8_t
{
    none,
    pyro,
    hydro,
    cryo,
    electro,
    anemo,
    geo,
    dendro,
    physical
};

enum class StatType : uint8_t
{
    none,

    hp,
    atk,
    def,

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
    physical_dmg,

    count
};

struct StatBlock
{
    std::array<double, static_cast<size_t>(StatType::count)> stats{};

    double& operator[](StatType s)
    {
        return stats[static_cast<size_t>(s)];
    }
    double operator[](StatType s) const
    {
        return stats[static_cast<size_t>(s)];
    }
};

enum class WeaponType : uint8_t
{
    none,
    sword,
    polearm,
    catalyst,
    claymore,
    bow
};

} // namespace genshin

