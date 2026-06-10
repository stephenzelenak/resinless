#include "score.h"
#include "artifact.h"

namespace genshin {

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

} // namespace genshin

