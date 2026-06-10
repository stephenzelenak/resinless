#include "character.h"

#include "artifact.h"
#include "constants.h"
#include "genshin_types.h"
#include "json_loader.h"
#include "utils.h"

#include <cstdint>
#include <iostream>

namespace genshin {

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

        SZ_DBG("Successfully loaded %s (%s)", new_character.name.c_str(), new_character.id.c_str());
        SZ_DBG("  Rarity    : %s", (rarity_to_string(new_character.rarity)).c_str());
        SZ_DBG("  Element   : %s", (element_to_string(new_character.element)).c_str());
        SZ_DBG("  Weapon    : %s", (weapon_type_to_string(new_character.weapon_type)).c_str());
        SZ_DBG("  Base HP   : %.0f", new_character.base_stats[StatType::hp]);
        SZ_DBG("  Base ATK  : %.0f", new_character.base_stats[StatType::atk]);
        SZ_DBG("  Base DEF  : %.0f", new_character.base_stats[StatType::def]);
        SZ_DBG("  Base ER   : %.0f", new_character.base_stats[StatType::energy_recharge]);
        SZ_DBG("  Base EM   : %.0f", new_character.base_stats[StatType::elemental_mastery]);
        SZ_DBG("  CRIT Rate : %.1f", new_character.base_stats[StatType::crit_rate]);
        SZ_DBG("  CRIT DMG  : %.1f", new_character.base_stats[StatType::crit_dmg]);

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

    std::cout << "===" << computed.name << "===" << '\n';
    std::cout << "Max HP: " << computed.base_stats[StatType::hp] << '\n';
    std::cout << "ATK: " << computed.base_stats[StatType::atk] << '\n';
    std::cout << "DEF: " << computed.base_stats[StatType::def] << '\n';
    std::cout << "Elemental Mastery: " << computed.base_stats[StatType::elemental_mastery] << '\n';
    std::cout << "Crit RATE% : " << computed.base_stats[StatType::crit_rate] << '\n';
    std::cout << "Crit DMG% : " << computed.base_stats[StatType::crit_dmg] << '\n';
    std::cout << "Energy Recharge% : " << computed.base_stats[StatType::energy_recharge] << '\n';
    std::cout << "Elemental DMG Bonus% : " << elem_dmg << '\n';
    std::cout << "Healing Bonus% : " << computed.base_stats[StatType::healing_bonus] << '\n';
}

} // namespace genshin

