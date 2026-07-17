#pragma once

#include "artifact.h"
#include "artifact_set.h"
#include "genshin_types.h"
#include "weapon.h"

#include <array>
#include <expected>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

namespace genshin {

struct AscensionStat
{
    StatType stat;
    double value = 0.0;
};

struct Character
{
    std::string id;
    std::string name;
    Element element = Element::none;
    WeaponType weapon_type = WeaponType::none;
    Rarity rarity = Rarity::five_star;
    std::optional<Weapon> weapon;
    StatBlock base_stats{};
    AscensionStat ascension_stat;
    std::array<std::optional<Artifact>, 5> artifact_slots;
};

auto load_characters() -> std::expected<std::vector<Character>, std::string>;
void equip_artifact(Character& c, Artifact a);
std::unordered_map<uint16_t, int> count_set_pieces(const Character& c);
Character calculate_total_stats(const Character& c, const std::vector<ArtifactSet>& set_catalog);
std::optional<Character> find_character_by_id(const std::vector<Character>& characters,
                                              const std::string& character_id);

void print_character_stats(const Character& c, const std::vector<ArtifactSet>& set_catalog);

} // namespace genshin

