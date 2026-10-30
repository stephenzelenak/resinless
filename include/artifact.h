#pragma once

#include "genshin_types.h"

#include <array>
#include <cstdint>
#include <vector>

namespace genshin {

static constexpr size_t SUBSTAT_TYPE_COUNT = 10;
struct ArtifactSet;

enum class ArtifactSlot : uint8_t
{
    flower,
    feather,
    sands,
    goblet,
    circlet
};

enum class RollQuality : uint8_t
{
    low,
    mid_low,
    mid_high,
    high
};

struct Affix
{
    double value = 0.0;
    std::array<RollQuality, 6> rolls{};
    StatType stat = StatType::hp;
    uint8_t roll_count = 0;
};

struct Artifact
{
    double main_stat_value = 0.0;
    std::array<Affix, 4> substats = {};
    uint16_t set_index = 0; // position in the vector from load_artifact_sets(). Sets must not be reordered after load.
    Rarity rarity = Rarity::five_star;
    ArtifactSlot slot = ArtifactSlot::flower;
    StatType main_stat = StatType::hp;
    uint8_t level = 0;
    uint8_t substat_count = 0;
};

struct SubstatRoll
{
    double value;
    RollQuality quality;
};

struct SubstatPool
{
    std::array<StatType, SUBSTAT_TYPE_COUNT> stats;
    size_t size = 0;
    int total_weight = 0;
};

Artifact generate_artifact(Rarity r);
StatType generate_main_stat(ArtifactSlot slot);
void level_artifact_once(Artifact& artifact);
void level_artifact_to_max(Artifact& artifact);
void print_artifact(const Artifact& artifact, const std::vector<ArtifactSet>& set_catalog);

double get_main_stat_value(Rarity r, StatType stat, uint8_t level);

bool is_substat(StatType stat);
const std::array<double, 4>& get_substat_values(StatType stat);
SubstatRoll roll_substat_value(StatType stat);

} // namespace genshin
