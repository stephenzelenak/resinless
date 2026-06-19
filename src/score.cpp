#include "score.h"
#include "artifact.h"
#include "character.h"
#include "genshin_types.h"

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

double score_build(const Character& character, const StatBlock& weights)
{
    double score = 0.0;
    Character totals = calculate_total_stats(character);

    for (const auto& artifact : character.artifact_slots)
    {
        if (artifact.has_value())
        {
            score += score_artifact(*artifact, weights);
        }
    }

    // Remove value of CRIT Rate over cap
    double total_crit_rate = totals.base_stats[StatType::crit_rate];
    double over_cap = total_crit_rate - CRIT_RATE_CAP;
    if (over_cap > 0.0)
    {
        score -= weights[StatType::crit_rate] * (over_cap / get_substat_values(StatType::crit_rate)[3]);
    }

    return score;
}

} // namespace genshin

