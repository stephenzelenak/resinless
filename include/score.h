#pragma once

#include "artifact.h"
#include "genshin_types.h"

// one main stat is worth approximately 8 substat rolls
inline constexpr double MAIN_STAT_SCALE = 8.0;

namespace genshin {

double score_artifact(const Artifact& artifact, const StatBlock& weights);

} // namespace genshin

