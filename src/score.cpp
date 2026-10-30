#include "score.h"
#include "artifact.h"
#include "artifact_set.h"
#include "character.h"
#include "genshin_types.h"

#include <algorithm>

namespace genshin {

static constexpr double CRIT_RATE_CAP = 100.0;

// How good is any one artifact, given a character's stat weights
double score_artifact(const Artifact& artifact, const StatBlock& weights)
{
    double score = 0.0;

    double max_mainstat_value = get_main_stat_value(artifact.rarity, artifact.main_stat, 20);

    // add main stat value to score
    score += weights[artifact.main_stat] * (artifact.main_stat_value / max_mainstat_value) * MAIN_STAT_SCALE;

    // add substat values to score
    for (size_t i = 0; i < artifact.substat_count; ++i)
    {
        const Affix& substat = artifact.substats[i];
        double max_roll = get_substat_values(substat.stat)[3];
        score += weights[substat.stat] * (substat.value / max_roll);
    }

    return score;
}

// Must cover the same CRIT Rate sources as calculate_total_stats().
// Kept separate because calculating the full StatBlock was slow.
double score_build(const Character& character, const StatBlock& weights, const std::vector<ArtifactSet>& set_catalog,
                   const SetPieceCounts& set_pieces)
{
    double score = 0.0;
    double artifact_crit_rate = 0.0;
    double character_crit_rate = character.base_stats[StatType::crit_rate];

    if (character.weapon && character.weapon->secondary_stat == StatType::crit_rate)
    {
        character_crit_rate += character.weapon->secondary_stat_value;
    }

    if (character.ascension_stat.stat == StatType::crit_rate)
    {
        character_crit_rate += character.ascension_stat.value;
    }

    for (const auto& artifact : character.artifact_slots)
    {
        if (!artifact.has_value())
        {
            continue;
        }

        score += score_artifact(*artifact, weights);

        if (artifact->main_stat == StatType::crit_rate)
        {
            artifact_crit_rate += artifact->main_stat_value;
        }
        for (size_t i = 0; i < artifact->substat_count; ++i)
        {
            if (artifact->substats[i].stat == StatType::crit_rate)
            {
                artifact_crit_rate += artifact->substats[i].value;
            }
        }
    }

    for (const auto& [set_index, pieces] : set_pieces)
    {
        if (pieces < 2)
        {
            continue;
        }

        const ArtifactSet& set = set_catalog[set_index];
        if (!set.two_pc_stats)
        {
            continue;
        }

        const StatBlock& two_pc_stats = *set.two_pc_stats;

        character_crit_rate += two_pc_stats[StatType::crit_rate];

        for (size_t i = 0; i < static_cast<size_t>(StatType::count); ++i)
        {
            const StatType stat = static_cast<StatType>(i);
            const double value = two_pc_stats[stat];
            if (value == 0.0)
            {
                continue;
            }
            if (is_substat(stat))
            {
                double max_roll = get_substat_values(stat)[3];
                score += (value / max_roll) * weights[stat];
            }
            else
            {
                score += (weights[stat] * value / get_main_stat_value(Rarity::five_star, stat, 20)) * MAIN_STAT_SCALE;
            }
        }
    }

    // Remove value of CRIT Rate over cap, but only the portion the artifacts
    // contributed — CRIT from the character/weapon was never added to score.
    double total_crit_rate = artifact_crit_rate + character_crit_rate;
    double over_cap = total_crit_rate - CRIT_RATE_CAP;

    double wasted_crit_rate = std::min(over_cap, artifact_crit_rate);
    if (wasted_crit_rate > 0.0)
    {
        score -= weights[StatType::crit_rate] * (wasted_crit_rate / get_substat_values(StatType::crit_rate)[3]);
    }

    return score;
}

} // namespace genshin
