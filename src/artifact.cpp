#include "artifact.h"

#include "rng.h"
#include "szlib.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <iterator>
#include <random>
#include <string>

namespace genshin {

static constexpr StatType sands_main_stat_pool[] = {StatType::hp_percent, StatType::atk_percent, StatType::def_percent,
                                                    StatType::energy_recharge, StatType::elemental_mastery};

static constexpr StatType goblet_main_stat_pool[] = {
    StatType::hp_percent, StatType::atk_percent, StatType::def_percent, StatType::elemental_mastery,
    StatType::pyro_dmg,   StatType::hydro_dmg,   StatType::cryo_dmg,    StatType::electro_dmg,
    StatType::anemo_dmg,  StatType::geo_dmg,     StatType::dendro_dmg,  StatType::physical_dmg};

static constexpr StatType circlet_main_stat_pool[] = {
    StatType::hp_percent, StatType::atk_percent, StatType::def_percent,  StatType::elemental_mastery,
    StatType::crit_rate,  StatType::crit_dmg,    StatType::healing_bonus};

static constexpr StatType all_substats[] = {StatType::hp,
                                            StatType::atk,
                                            StatType::def,
                                            StatType::hp_percent,
                                            StatType::atk_percent,
                                            StatType::def_percent,
                                            StatType::elemental_mastery,
                                            StatType::energy_recharge,
                                            StatType::crit_rate,
                                            StatType::crit_dmg};

// Each weights array must stay in the same order as its corresponding pool array
static constexpr double sands_main_stat_weights[] = {26.68, 26.68, 26.68, 10.0, 10.0};
static constexpr double goblet_main_stat_weights[] = {19.25, 19.25, 19.25, 2.5, 5, 5, 5, 5, 5, 5, 5, 5};
static constexpr double circlet_main_stat_weights[] = {22, 22, 22, 4, 10, 10, 10};
static constexpr int substat_weights[] = {6, 6, 6, 4, 4, 4, 4, 4, 3, 3};

static constexpr double NA = -1.0;

// clang-format off
static constexpr double main_stat_hp_flat[3][6] = {
//                +0      +4      +8     +12     +16     +20
    /* 3★ */ { 430.0,  918.0, 1405.0, 1893.0,   NA,     NA  },
    /* 4★ */ { 645.0, 1377.0, 2108.0, 2839.0, 3571.0,   NA  },
    /* 5★ */ { 717.0, 1530.0, 2342.0, 3155.0, 3967.0, 4780.0 }
};

static constexpr double main_stat_atk_flat[3][6] = {
//               +0      +4      +8     +12     +16     +20
    /* 3★ */ { 28.0,   60.0,   91.0,  123.0,   NA,     NA  },
    /* 4★ */ { 42.0,   90.0,  137.0,  185.0,  232.0,   NA  },
    /* 5★ */ { 47.0,  100.0,  152.0,  205.0,  258.0,  311.0 }
};

static constexpr double main_stat_hp_atk_percent[3][6] = {
//              +0       +4      +8     +12     +16     +20
    /* 3★ */ { 5.2,    11.2,   17.1,   23.1,    NA,     NA  },
    /* 4★ */ { 6.3,    13.4,   20.6,   27.7,   34.8,    NA  },
    /* 5★ */ { 7.0,    14.9,   22.8,   30.8,   38.7,   46.6 }
};

static constexpr double main_stat_def_percent[3][6] = {
//              +0       +4      +8     +12     +16     +20
    /* 3★ */ { 6.6,    14.0,   21.4,   28.8,    NA,     NA  },
    /* 4★ */ { 7.9,    16.8,   25.7,   34.6,   43.5,    NA  },
    /* 5★ */ { 8.7,    18.6,   28.6,   38.5,   48.4,   58.3 }
};

static constexpr double main_stat_elemental_mastery[3][6] = {
//               +0      +4      +8     +12     +16     +20
    /* 3★ */ { 21.0,   44.8,   68.5,   92.3,    NA,     NA  },
    /* 4★ */ { 25.2,   53.7,   82.2,  110.8,  139.3,    NA  },
    /* 5★ */ { 28.0,   59.7,   91.4,  123.1,  154.8,  186.5 }
};

static constexpr double main_stat_energy_recharge[3][6] = {
//              +0       +4      +8     +12     +16     +20
    /* 3★ */ { 5.8,    12.4,   19.0,   25.6,    NA,     NA  },
    /* 4★ */ { 7.0,    14.9,   22.8,   30.8,   38.7,    NA  },
    /* 5★ */ { 7.8,    16.6,   25.4,   34.2,   43.0,   51.8 }
};

static constexpr double main_stat_dmg_bonus[3][6] = {
//              +0       +4      +8     +12     +16     +20
    /* 3★ */ { 5.2,    11.2,   17.1,   23.1,    NA,     NA  },
    /* 4★ */ { 6.3,    13.4,   20.6,   27.7,   34.8,    NA  },
    /* 5★ */ { 7.0,    14.9,   22.8,   30.8,   38.7,   46.6 }
};

static constexpr double main_stat_phys_dmg[3][6] = {
//              +0       +4      +8     +12     +16     +20
    /* 3★ */ { 6.6,    14.0,   21.4,   28.8,    NA,     NA  },
    /* 4★ */ { 7.9,    16.8,   25.7,   34.6,   43.5,    NA  },
    /* 5★ */ { 8.7,    18.6,   28.6,   38.5,   48.4,   58.3 }
};

static constexpr double main_stat_crit_rate[3][6] = {
//              +0       +4      +8     +12     +16     +20
    /* 3★ */ { 3.5,     7.5,   11.4,   15.4,    NA,     NA  },
    /* 4★ */ { 4.2,     9.0,   13.7,   18.5,   23.2,    NA  },
    /* 5★ */ { 4.7,     9.9,   15.2,   20.5,   25.8,   31.1 }
};

static constexpr double main_stat_crit_dmg[3][6] = {
//              +0       +4      +8     +12     +16     +20
    /* 3★ */ { 7.0,    14.9,   22.8,   30.8,    NA,     NA  },
    /* 4★ */ { 8.4,    17.9,   27.4,   36.9,   46.4,    NA  },
    /* 5★ */ { 9.3,    19.9,   30.5,   41.0,   51.6,   62.2 }
};

static constexpr double main_stat_healing_bonus[3][6] = {
//              +0       +4      +8     +12     +16     +20
    /* 3★ */ { 4.0,     8.6,   13.2,   17.8,    NA,     NA  },
    /* 4★ */ { 4.8,    10.3,   15.8,   21.3,   26.8,    NA  },
    /* 5★ */ { 5.4,    11.5,   17.6,   23.7,   29.8,   35.9 }
};
// clang-format on

std::array<StatType, 10> build_substat_pool(const Artifact& a, size_t& out_size)
{
    std::array<StatType, 10> pool;
    out_size = 0;

    for (const StatType& stat : all_substats)
    {
        if (stat == a.main_stat)
            continue;
        auto match = std::find_if(a.substats.begin(), a.substats.begin() + a.substat_count,
                                  [&stat](const Affix& affix) { return affix.stat == stat; });
        if (match != a.substats.begin() + a.substat_count)
            continue;

        pool[out_size++] = stat;
    }

    return pool;
}

uint8_t get_number_of_starting_substats(Rarity r)
{
    switch (r)
    {
    case Rarity::one_star:
        return 0;
    case Rarity::two_star:
        return roll_chance(0.20) ? 1 : 0;
    case Rarity::three_star:
        return roll_chance(0.20) ? 2 : 1;
    case Rarity::four_star:
        return roll_chance(0.20) ? 3 : 2;
    case Rarity::five_star:
        return roll_chance(0.20) ? 4 : 3;
    default:
        SZ_ASSERT(false);
    }
}

uint8_t get_max_artifact_level(Rarity r)
{
    switch (r)
    {
    case Rarity::one_star:
    case Rarity::two_star:
        return 4;
    case Rarity::three_star:
        return 12;
    case Rarity::four_star:
        return 16;
    case Rarity::five_star:
        return 20;
    default:
        SZ_ASSERT(false);
    }
}

// Returns the index of the last valid column in the main stat lookup tables for this rarity.
// e.g. 5★ max level is 20, so max index is 20 / 4 = 5
uint8_t get_max_level_index(Rarity r)
{
    return get_max_artifact_level(r) / 4;
}

// Converts a Rarity enum to a row index for the main stat lookup tables.
// three_star (3) → 0, four_star (4) → 1, five_star (5) → 2
uint8_t rarity_to_index(Rarity r)
{
    return static_cast<uint8_t>(r) - 3;
}

double get_main_stat_value(Rarity r, StatType stat, uint8_t level)
{
    uint8_t ri = rarity_to_index(r);
    uint8_t lower_index = level / 4;
    uint8_t remainder = level % 4;

    const double* table = nullptr;
    switch (stat)
    {
    case StatType::hp:
        table = main_stat_hp_flat[ri];
        break;
    case StatType::atk:
        table = main_stat_atk_flat[ri];
        break;

    case StatType::hp_percent:
    case StatType::atk_percent:
        table = main_stat_hp_atk_percent[ri];
        break;

    case StatType::def_percent:
        table = main_stat_def_percent[ri];
        break;
    case StatType::elemental_mastery:
        table = main_stat_elemental_mastery[ri];
        break;
    case StatType::energy_recharge:
        table = main_stat_energy_recharge[ri];
        break;

    case StatType::pyro_dmg:
    case StatType::hydro_dmg:
    case StatType::cryo_dmg:
    case StatType::electro_dmg:
    case StatType::anemo_dmg:
    case StatType::geo_dmg:
    case StatType::dendro_dmg:
        table = main_stat_dmg_bonus[ri];
        break;

    case StatType::physical_dmg:
        table = main_stat_phys_dmg[ri];
        break;

    case StatType::crit_rate:
        table = main_stat_crit_rate[ri];
        break;
    case StatType::crit_dmg:
        table = main_stat_crit_dmg[ri];
        break;
    case StatType::healing_bonus:
        table = main_stat_healing_bonus[ri];
        break;

    default:
        SZ_ASSERT(false);
        return 0.0;
    }

    if (remainder == 0)
    {
        return table[lower_index];
    }

    double lower = table[lower_index];
    double upper = table[lower_index + 1];

    return lower + (upper - lower) * (remainder / 4.0);
}

double calculate_crit_value(const Artifact& a)
{
    double crit_rate = 0;
    double crit_dmg = 0;

    for (size_t i = 0; i < a.substat_count; ++i)
    {
        if (a.substats[i].stat == StatType::crit_rate)
        {
            crit_rate = a.substats[i].value;
        }
        else if (a.substats[i].stat == StatType::crit_dmg)
        {
            crit_dmg = a.substats[i].value;
        }
    }

    return (crit_rate * 2) + crit_dmg;
}

Artifact generate_artifact(Rarity r)
{
    Artifact new_artifact;
    new_artifact.rarity = r;

    new_artifact.slot = static_cast<ArtifactSlot>(roll_int(0, 4));
    new_artifact.main_stat = generate_main_stat(new_artifact.slot);
    new_artifact.main_stat_value = get_main_stat_value(r, new_artifact.main_stat, 0);

    uint8_t starting_substats = get_number_of_starting_substats(new_artifact.rarity);

    for (size_t i = 0; i < starting_substats; ++i)
    {
        size_t pool_size = 0;
        std::array<StatType, 10> substat_pool = build_substat_pool(new_artifact, pool_size);
        std::discrete_distribution<int> dist(std::begin(substat_weights), std::begin(substat_weights) + pool_size);
        StatType picked = substat_pool[dist(get_rng())];

        auto [value, quality] = roll_substat_value(picked);
        new_artifact.substats[i] = {value, {quality}, picked, 1};
        new_artifact.substat_count++;
    }

    SZ_DBG("Roll count: %d", (int)new_artifact.substats[0].roll_count);
    SZ_DBG("# of starting substats: %d", (int)new_artifact.substat_count);

    return new_artifact;
}

StatType generate_main_stat(ArtifactSlot slot)
{
    switch (slot)
    {
    case ArtifactSlot::flower:
        return StatType::hp;

    case ArtifactSlot::feather:
        return StatType::atk;

    case ArtifactSlot::sands: {
        static std::discrete_distribution<int> dist(std::begin(sands_main_stat_weights),
                                                    std::end(sands_main_stat_weights));
        return sands_main_stat_pool[dist(get_rng())];
    }

    case ArtifactSlot::goblet: {
        static std::discrete_distribution<int> dist(std::begin(goblet_main_stat_weights),
                                                    std::end(goblet_main_stat_weights));
        return goblet_main_stat_pool[dist(get_rng())];
    }

    case ArtifactSlot::circlet: {
        static std::discrete_distribution<int> dist(std::begin(circlet_main_stat_weights),
                                                    std::end(circlet_main_stat_weights));
        return circlet_main_stat_pool[dist(get_rng())];
    }
    default:
        SZ_ASSERT(false);
    }
}

void level_artifact_once(Artifact& a)
{
    SZ_ASSERT(a.level < get_max_artifact_level(a.rarity));

    ++a.level;
    a.main_stat_value = get_main_stat_value(a.rarity, a.main_stat, a.level);

    const bool should_roll = (a.level % 4) == 0;

    if (should_roll)
    {
        if (a.substat_count < 4)
        {
            size_t pool_size = 0;
            std::array<StatType, 10> substat_pool = build_substat_pool(a, pool_size);
            SZ_ASSERT(pool_size > 0);

            const size_t n = static_cast<size_t>(roll_int(0, static_cast<int>(pool_size) - 1));
            auto [value, quality] = roll_substat_value(substat_pool[n]);

            a.substats[a.substat_count] = Affix{value, {quality}, substat_pool[n], 1};
            ++a.substat_count;
        }
        else
        {
            size_t n = static_cast<size_t>(roll_int(0, static_cast<int>(a.substat_count) - 1));
            Affix& selected_affix = a.substats[n];
            SubstatRoll roll = roll_substat_value(selected_affix.stat);

            selected_affix.value += roll.value;
            selected_affix.rolls[selected_affix.roll_count] = roll.quality;
            ++selected_affix.roll_count;
        }
    }
}

void level_artifact_to_20(Artifact& a)
{
    SZ_ASSERT(a.level < get_max_artifact_level(a.rarity));

    while (a.level < get_max_artifact_level(a.rarity))
    {
        level_artifact_once(a);
    }
}

std::string to_string(ArtifactSlot slot)
{
    switch (slot)
    {
    case ArtifactSlot::flower:
        return "Flower";
    case ArtifactSlot::feather:
        return "Feather";
    case ArtifactSlot::sands:
        return "Sands";
    case ArtifactSlot::goblet:
        return "Goblet";
    case ArtifactSlot::circlet:
        return "Circlet";
    default:
        SZ_ASSERT(false);
    }
}

std::string to_string(StatType stat)
{
    switch (stat)
    {
    case StatType::hp:
        return "HP";
    case StatType::atk:
        return "ATK";
    case StatType::def:
        return "DEF";
    case StatType::hp_percent:
        return "HP%";
    case StatType::atk_percent:
        return "ATK%";
    case StatType::def_percent:
        return "DEF%";
    case StatType::elemental_mastery:
        return "EM";
    case StatType::energy_recharge:
        return "Energy Recharge%";
    case StatType::crit_rate:
        return "CRIT Rate%";
    case StatType::crit_dmg:
        return "CRIT DMG%";
    case StatType::healing_bonus:
        return "Healing Bonus%";
    case StatType::pyro_dmg:
        return "Pyro DMG%";
    case StatType::hydro_dmg:
        return "Hydro DMG%";
    case StatType::cryo_dmg:
        return "Cryo DMG%";
    case StatType::electro_dmg:
        return "Electro DMG%";
    case StatType::anemo_dmg:
        return "Anemo DMG%";
    case StatType::geo_dmg:
        return "Geo DMG%";
    case StatType::dendro_dmg:
        return "Dendro DMG%";
    case StatType::physical_dmg:
        return "Physical DMG%";
    default:
        return "Unknown";
    }
}

void print_artifact(const Artifact& a)
{
    std::cout << "=== " << to_string(a.slot) << " ===\n";
    std::cout << "Rarity: " << (int)a.rarity << "*\n";
    std::cout << "Level: +" << (int)a.level << "\n";
    std::cout << "Main Stat: " << to_string(a.main_stat) << " " << a.main_stat_value << '\n';

    for (size_t i = 0; i < a.substat_count; ++i)
    {
        if (a.substats[i].stat == StatType::crit_rate || a.substats[i].stat == StatType::crit_dmg)
        {
            double crit_value = calculate_crit_value(a);
            std::cout << "CRIT value: " << crit_value << '\n';
            break;
        }
    }

    std::cout << "Substats:\n";

    for (size_t i = 0; i < a.substat_count; ++i)
    {
        const Affix& substat = a.substats[i];
        std::cout << "  " << to_string(substat.stat) << " " << substat.value << " (" << (int)substat.roll_count
                  << " rolls)\n";
    }

    std::cout << '\n';
}

// Returns substat roll values by substat and RollQuality: low, mid_low, mid_high, high
std::array<double, 4> get_substat_values(StatType stat)
{
    switch (stat)
    {
    case StatType::hp:
        return {209.13, 239.00, 268.88, 298.75};

    case StatType::atk:
        return {13.62, 15.56, 17.51, 19.45};

    case StatType::def:
        return {16.20, 18.52, 20.83, 23.15};

    case StatType::hp_percent:
    case StatType::atk_percent:
        return {4.08, 4.66, 5.25, 5.83};

    case StatType::def_percent:
        return {5.10, 5.83, 6.56, 7.29};

    case StatType::elemental_mastery:
        return {16.32, 18.65, 20.98, 23.31};

    case StatType::energy_recharge:
        return {4.53, 5.18, 5.83, 6.48};

    case StatType::crit_rate:
        return {2.72, 3.11, 3.50, 3.89};

    case StatType::crit_dmg:
        return {5.44, 6.22, 6.99, 7.77};

    default:
        throw std::runtime_error("Invalid substat type.");
    }
}

SubstatRoll roll_substat_value(StatType stat)
{
    const std::array<double, 4> values = get_substat_values(stat);
    const int index = roll_int(0, 3);

    return SubstatRoll{values[index], static_cast<RollQuality>(index)};
}

} // namespace genshin

