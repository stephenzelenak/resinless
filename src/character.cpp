#include "character.h"

#include "artifact.h"
#include "constants.h"
#include "genshin_types.h"
#include "json_loader.h"

#include <cstdint>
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
    if (s == "hp")
        return StatType::hp;
    if (s == "atk")
        return StatType::atk;
    if (s == "def")
        return StatType::def;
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
            .ascension_stat = {.stat = stat_type_from_string(character["ascension_stat"]["stat"]),
                               .value = character["ascension_stat"]["value"]},
            .artifact_slots = {}};

        new_character.base_stats[StatType::hp] = character["base_stats"]["hp"];
        new_character.base_stats[StatType::atk] = character["base_stats"]["atk"];
        new_character.base_stats[StatType::def] = character["base_stats"]["def"];
        new_character.base_stats[StatType::energy_recharge] = default_energy_recharge;
        new_character.base_stats[StatType::crit_rate] = default_crit_rate;
        new_character.base_stats[StatType::crit_dmg] = default_crit_dmg;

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
            // Main stat
            if (artifact->main_stat == StatType::hp_percent)
                computed.base_stats[StatType::hp] += c.base_stats[StatType::hp] * (artifact->main_stat_value / 100.0);
            else if (artifact->main_stat == StatType::atk_percent)
                computed.base_stats[StatType::atk] += c.base_stats[StatType::atk] * (artifact->main_stat_value / 100.0);
            else if (artifact->main_stat == StatType::def_percent)
                computed.base_stats[StatType::def] += c.base_stats[StatType::def] * (artifact->main_stat_value / 100.0);
            else
                computed.base_stats[artifact->main_stat] += artifact->main_stat_value;

            // Substats
            for (uint8_t i = 0; i < artifact->substat_count; ++i)
            {
                const auto& substat = artifact->substats[i];
                if (substat.stat == StatType::hp_percent)
                    computed.base_stats[StatType::hp] += c.base_stats[StatType::hp] * (substat.value / 100.0);
                else if (substat.stat == StatType::atk_percent)
                    computed.base_stats[StatType::atk] += c.base_stats[StatType::atk] * (substat.value / 100.0);
                else if (substat.stat == StatType::def_percent)
                    computed.base_stats[StatType::def] += c.base_stats[StatType::def] * (substat.value / 100.0);
                else
                    computed.base_stats[substat.stat] += substat.value;
            }
        }
    }

    if (c.ascension_stat.stat == StatType::hp_percent)
        computed.base_stats[StatType::hp] += c.base_stats[StatType::hp] * (c.ascension_stat.value / 100.0);
    else if (c.ascension_stat.stat == StatType::atk_percent)
        computed.base_stats[StatType::atk] += c.base_stats[StatType::atk] * (c.ascension_stat.value / 100.0);
    else if (c.ascension_stat.stat == StatType::def_percent)
        computed.base_stats[StatType::def] += c.base_stats[StatType::def] * (c.ascension_stat.value / 100.0);
    else
        computed.base_stats[c.ascension_stat.stat] += c.ascension_stat.value;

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

    double elem_dmg = computed.base_stats[StatType::pyro_dmg] + computed.base_stats[StatType::hydro_dmg] +
                      computed.base_stats[StatType::cryo_dmg] + computed.base_stats[StatType::electro_dmg] +
                      computed.base_stats[StatType::anemo_dmg] + computed.base_stats[StatType::geo_dmg] +
                      computed.base_stats[StatType::dendro_dmg] + computed.base_stats[StatType::physical_dmg];

    std::cout << "===" << computed.name << "===" << std::endl;
    std::cout << "Max HP: " << computed.base_stats[StatType::hp] << std::endl;
    std::cout << "ATK: " << computed.base_stats[StatType::atk] << std::endl;
    std::cout << "DEF: " << computed.base_stats[StatType::def] << std::endl;
    std::cout << "Elemental Mastery: " << computed.base_stats[StatType::elemental_mastery] << std::endl;
    std::cout << "Crit RATE% : " << computed.base_stats[StatType::crit_rate] << std::endl;
    std::cout << "Crit DMG% : " << computed.base_stats[StatType::crit_dmg] << std::endl;
    std::cout << "Energy Recharge% : " << computed.base_stats[StatType::energy_recharge] << std::endl;
    std::cout << "Elemental DMG Bonus% : " << elem_dmg << std::endl;
    std::cout << "Healing Bonus% : " << computed.base_stats[StatType::healing_bonus] << std::endl;
}

} // namespace genshin

