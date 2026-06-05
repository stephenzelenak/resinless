#include "character.h"

#include "artifact.h"
#include "constants.h"
#include "json_loader.h"

#include <iostream>

namespace genshin {

static WeaponType weapon_type_from_string(const std::string& s)
{
    if (s == "sword")
        return WeaponType::sword;
    if (s == "polearm")
        return WeaponType::polearm;
    if (s == "catalyst")
        return WeaponType::catalyst;
    if (s == "claymore")
        return WeaponType::claymore;
    if (s == "bow")
        return WeaponType::bow;

    return WeaponType::none;
}

static Element element_from_string(const std::string& s)
{
    if (s == "pyro")
        return Element::pyro;
    if (s == "hydro")
        return Element::hydro;
    if (s == "cryo")
        return Element::cryo;
    if (s == "electro")
        return Element::electro;
    if (s == "anemo")
        return Element::anemo;
    if (s == "geo")
        return Element::geo;
    if (s == "dendro")
        return Element::dendro;

    return Element::none;
}

static StatType stat_type_from_string(const std::string& s)
{
    if (s == "hp_flat")
        return StatType::hp_flat;
    if (s == "atk_flat")
        return StatType::atk_flat;
    if (s == "def_flat")
        return StatType::def_flat;
    if (s == "atk_percent")
        return StatType::atk_percent;
    if (s == "hp_percent")
        return StatType::hp_percent;
    if (s == "def_percent")
        return StatType::def_percent;
    if (s == "energy_recharge")
        return StatType::energy_recharge;
    if (s == "elemental_mastery")
        return StatType::elemental_mastery;
    if (s == "crit_rate")
        return StatType::crit_rate;
    if (s == "crit_dmg")
        return StatType::crit_dmg;
    if (s == "healing_bonus")
        return StatType::healing_bonus;
    if (s == "pyro_dmg")
        return StatType::pyro_dmg;
    if (s == "hydro_dmg")
        return StatType::hydro_dmg;
    if (s == "cryo_dmg")
        return StatType::cryo_dmg;
    if (s == "electro_dmg")
        return StatType::electro_dmg;
    if (s == "anemo_dmg")
        return StatType::anemo_dmg;
    if (s == "geo_dmg")
        return StatType::geo_dmg;
    if (s == "dendro_dmg")
        return StatType::dendro_dmg;
    if (s == "physical_dmg")
        return StatType::physical_dmg;

    return StatType::none; // For now, just don't crash
}

auto load_characters() -> std::expected<std::vector<Character>, std::string>
{
    const std::filesystem::path character_json_path = DATA_DIR / "characters.json";

    std::expected<nlohmann::json, std::string> characters_json = load_json(character_json_path);
    if (!characters_json)
    {
        return std::unexpected(characters_json.error());
    }

    const auto& defaults = characters_json.value()["defaults"]["base_combat_stats"];
    double default_crit_rate = defaults["crit_rate"];
    double default_crit_dmg = defaults["crit_dmg"];
    double default_energy_recharge = defaults["energy_recharge"];

    std::vector<Character> characters;
    for (const auto& character : characters_json.value()["characters"])
    {
        Character new_character = {
            .id = character["id"],
            .name = character["name"],
            .element = element_from_string(character["element"]),
            .weapon_type = weapon_type_from_string(character["weapon_type"]),
            .rarity = character["rarity"],
            .base_stats =
                {
                    .max_hp = character["base_stats"]["max_hp"],
                    .atk = character["base_stats"]["atk"],
                    .def = character["base_stats"]["def"],
                    .energy_recharge = default_energy_recharge,
                    .crit_rate = default_crit_rate,
                    .crit_dmg = default_crit_dmg,
                },
            .ascension_stat = {.stat = stat_type_from_string(character["ascension_stat"]["stat"]),
                               .value = character["ascension_stat"]["value"]},
            .artifact_slots = {}};
        characters.push_back(std::move(new_character));
    }

    return characters;
}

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

    switch (c.ascension_stat.stat)
    {
    case StatType::hp_percent:
        computed.base_stats.max_hp += (c.ascension_stat.value * (c.base_stats.max_hp / 100.0));
        break;
    case StatType::atk_percent:
        computed.base_stats.atk += (c.ascension_stat.value * (c.base_stats.atk / 100.0));
        break;
    case StatType::def_percent:
        computed.base_stats.def += (c.ascension_stat.value * (c.base_stats.def / 100.0));
        break;

    case StatType::elemental_mastery:
        computed.base_stats.elemental_mastery += c.ascension_stat.value;
        break;
    case StatType::energy_recharge:
        computed.base_stats.energy_recharge += c.ascension_stat.value;
        break;

    case StatType::crit_rate:
        computed.base_stats.crit_rate += c.ascension_stat.value;
        break;
    case StatType::crit_dmg:
        computed.base_stats.crit_dmg += c.ascension_stat.value;
        break;

    case StatType::pyro_dmg:
        computed.base_stats.pyro_dmg += c.ascension_stat.value;
        break;
    case StatType::hydro_dmg:
        computed.base_stats.hydro_dmg += c.ascension_stat.value;
        break;
    case StatType::cryo_dmg:
        computed.base_stats.cryo_dmg += c.ascension_stat.value;
        break;
    case StatType::electro_dmg:
        computed.base_stats.electro_dmg += c.ascension_stat.value;
        break;
    case StatType::anemo_dmg:
        computed.base_stats.anemo_dmg += c.ascension_stat.value;
        break;
    case StatType::geo_dmg:
        computed.base_stats.geo_dmg += c.ascension_stat.value;
        break;
    case StatType::dendro_dmg:
        computed.base_stats.dendro_dmg += c.ascension_stat.value;
        break;
    case StatType::physical_dmg:
        computed.base_stats.physical_dmg += c.ascension_stat.value;
        break;

    default:
        break;
    }

    return computed;
}

std::optional<Character> find_character_by_id(const std::vector<Character>& characters, const std::string& character_id)
{
    for (const auto& character : characters)
    {
        if (character_id == character.id)
            return character;
    }

    return std::nullopt;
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

