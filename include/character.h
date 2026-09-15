#pragma once

#include "artifact.h"
#include "artifact_set.h"
#include "genshin_types.h"
#include "weapon.h"

#include <array>
#include <cstdint>
#include <expected>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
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

struct SetPieceCounts
{
    std::array<std::pair<uint16_t, int>, 5> entries;
    size_t size = 0;

    [[nodiscard]] auto begin() const
    {
        return entries.begin();
    }

    [[nodiscard]] auto end() const
    {
        return entries.begin() + size;
    }
};

auto load_characters() -> std::expected<std::vector<Character>, std::string>;
void equip_artifact(Character& c, const Artifact& a);
SetPieceCounts count_set_pieces(const Character& c);
int plan_progress(const SetPieceCounts& counts, const std::vector<std::pair<uint16_t, int>>& plan);
StatBlock calculate_total_stats(const Character& c, const std::vector<ArtifactSet>& set_catalog,
                                const SetPieceCounts& set_piece_counts);
std::optional<Character> find_character_by_id(const std::vector<Character>& characters, std::string_view character_id);

void print_character_stats(const Character& c, const std::vector<ArtifactSet>& set_catalog);

} // namespace genshin

