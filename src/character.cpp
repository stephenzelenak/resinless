#include "character.h"

#include "artifact.h"

#include <iostream>

namespace genshin {

void equip_artifact(Character& c, Artifact a)
{
    c.artifact_slots[static_cast<uint8_t>(a.slot)] = std::move(a);
}

Character calculate_total_stats(const Character& c)
{
    Character computed = c;
    for (const auto& artifact : c.artifact_slots)
    {
        if (artifact.has_value())
        {
            // Calc main stats first
            switch (artifact->main_stat)
            {
            case StatType::hp_flat:
                computed.base_stats.max_hp += artifact->main_stat_value;
                break;
            case StatType::atk_flat:
                computed.base_stats.atk += artifact->main_stat_value;
                break;

            case StatType::hp_percent:
                computed.base_stats.max_hp += (c.base_stats.max_hp * (artifact->main_stat_value / 100.0));
                break;
            case StatType::atk_percent:
                computed.base_stats.atk += (c.base_stats.atk * (artifact->main_stat_value / 100.0));
                break;
            case StatType::def_percent:
                computed.base_stats.def += (c.base_stats.def * (artifact->main_stat_value / 100.0));
                break;

            case StatType::energy_recharge:
                computed.base_stats.energy_recharge += artifact->main_stat_value;
                break;
            case StatType::elemental_mastery:
                computed.base_stats.elemental_mastery += artifact->main_stat_value;
                break;

            case StatType::crit_rate:
                computed.base_stats.crit_rate += artifact->main_stat_value;
                break;
            case StatType::crit_dmg:
                computed.base_stats.crit_dmg += artifact->main_stat_value;
                break;

            case StatType::healing_bonus:
                computed.base_stats.healing_bonus += artifact->main_stat_value;
                break;

            case StatType::pyro_dmg:
                computed.base_stats.pyro_dmg += artifact->main_stat_value;
                break;
            case StatType::hydro_dmg:
                computed.base_stats.hydro_dmg += artifact->main_stat_value;
                break;
            case StatType::cryo_dmg:
                computed.base_stats.cryo_dmg += artifact->main_stat_value;
                break;
            case StatType::electro_dmg:
                computed.base_stats.electro_dmg += artifact->main_stat_value;
                break;
            case StatType::anemo_dmg:
                computed.base_stats.anemo_dmg += artifact->main_stat_value;
                break;
            case StatType::geo_dmg:
                computed.base_stats.geo_dmg += artifact->main_stat_value;
                break;
            case StatType::dendro_dmg:
                computed.base_stats.dendro_dmg += artifact->main_stat_value;
                break;
            case StatType::physical_dmg:
                computed.base_stats.physical_dmg += artifact->main_stat_value;
                break;

            default:
                continue;
            }

            // Calc substats
            for (const auto& substat : artifact->substats)
            {
                switch (substat.stat)
                {
                case StatType::hp_flat:
                    computed.base_stats.max_hp += substat.value;
                    break;
                case StatType::atk_flat:
                    computed.base_stats.atk += substat.value;
                    break;
                case StatType::def_flat:
                    computed.base_stats.def += substat.value;
                    break;

                case StatType::hp_percent:
                    computed.base_stats.max_hp += (substat.value * (c.base_stats.max_hp / 100.0));
                    break;
                case StatType::atk_percent:
                    computed.base_stats.atk += (substat.value * (c.base_stats.atk / 100.0));
                    break;
                case StatType::def_percent:
                    computed.base_stats.def += (substat.value * (c.base_stats.def / 100.0));
                    break;

                case StatType::elemental_mastery:
                    computed.base_stats.elemental_mastery += substat.value;
                    break;
                case StatType::energy_recharge:
                    computed.base_stats.energy_recharge += substat.value;
                    break;

                case StatType::crit_rate:
                    computed.base_stats.crit_rate += substat.value;
                    break;
                case StatType::crit_dmg:
                    computed.base_stats.crit_dmg += substat.value;
                    break;

                default:
                    continue;
                }
            }
        }
    }

    return computed;
}

void print_character_stats(const Character& c)
{
    Character computed = calculate_total_stats(c);

    double elem_dmg = computed.base_stats.pyro_dmg + computed.base_stats.hydro_dmg + computed.base_stats.cryo_dmg +
                      computed.base_stats.electro_dmg + computed.base_stats.anemo_dmg + computed.base_stats.geo_dmg +
                      computed.base_stats.dendro_dmg + computed.base_stats.physical_dmg;

    std::cout << "===" << computed.name << "===" << std::endl;
    std::cout << "Max HP: " << computed.base_stats.max_hp << std::endl;
    std::cout << "ATK: " << computed.base_stats.atk << std::endl;
    std::cout << "DEF: " << computed.base_stats.def << std::endl;
    std::cout << "Elemental Mastery: " << computed.base_stats.elemental_mastery << std::endl;
    std::cout << "Crit RATE% : " << computed.base_stats.crit_rate << std::endl;
    std::cout << "Crit DMG% : " << computed.base_stats.crit_dmg << std::endl;
    std::cout << "Energy Recharge% : " << computed.base_stats.energy_recharge << std::endl;
    std::cout << "Elemental DMG Bonus% : " << elem_dmg << std::endl;
    std::cout << "Healing Bonus% : " << computed.base_stats.healing_bonus << std::endl;
}

} // namespace genshin

