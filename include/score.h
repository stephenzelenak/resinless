#pragma once

#include "artifact.h"
#include "genshin_types.h"

// A +20 main stat is worth ~8 max substat rolls of the same stat
inline constexpr double MAIN_STAT_SCALE = 8.0;

namespace genshin {

double score_artifact(const Artifact& artifact, const StatBlock& weights);

} // namespace genshin

