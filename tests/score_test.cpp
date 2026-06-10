#include "score.h"

#include "artifact.h"
#include "genshin_types.h"

#include <cassert>
#include <cmath>
#include <iostream>

using namespace genshin;

static bool approx(double a, double b)
{
    return std::abs(a - b) < 1e-9;
}

static Artifact make_artifact(ArtifactSlot slot, StatType main_stat)
{
    Artifact a = {};
    a.rarity = Rarity::five_star;
    a.slot = slot;
    a.main_stat = main_stat;
    a.main_stat_value = get_main_stat_value(a.rarity, main_stat, 20); // at +20
    return a;
}

static void add_substat(Artifact& a, StatType stat, RollQuality quality, int rolls = 1)
{
    assert(a.substat_count < a.substats.size());
    a.substats[a.substat_count].stat = stat;
    a.substats[a.substat_count].value = get_substat_values(stat)[static_cast<size_t>(quality)] * rolls;
    a.substat_count++;
}

// TEST: A weight of 1.0 should produce a score of exactly 1.0
void test_one_max_substat_scores_exactly_one()
{
    Artifact a = make_artifact(ArtifactSlot::flower, StatType::hp);
    add_substat(a, StatType::crit_rate, RollQuality::high);

    StatBlock weights = {};
    weights[StatType::crit_rate] = 1.0;

    assert(approx(score_artifact(a, weights), 1.0));
}

// TEST: A weight of 0.0 should produce a score of exactly 0.0
void test_zero_weights_scores_zero()
{
    Artifact a = make_artifact(ArtifactSlot::flower, StatType::hp);
    add_substat(a, StatType::crit_rate, RollQuality::high);
    add_substat(a, StatType::crit_dmg, RollQuality::high);

    StatBlock weights = {};

    assert(approx(score_artifact(a, weights), 0.0));
}

// TEST: A weight of 1.0 should produce a score of exactly 8.0 (MAIN_STAT_SCALE) for a main stat
void test_max_main_stat_scores_exactly_main_stat_scale()
{
    Artifact a = make_artifact(ArtifactSlot::goblet, StatType::electro_dmg);

    StatBlock weights = {};
    weights[StatType::electro_dmg] = 1.0;

    assert(approx(score_artifact(a, weights), MAIN_STAT_SCALE));
}

// TEST: Known game data for max 5* stat rolls
void test_known_game_values()
{
    // 5* artifact main stats at +20
    assert(approx(get_main_stat_value(Rarity::five_star, StatType::hp, 20), 4780.0));
    assert(approx(get_main_stat_value(Rarity::five_star, StatType::atk, 20), 311.0));
    assert(approx(get_main_stat_value(Rarity::five_star, StatType::hp_percent, 20), 46.6));
    assert(approx(get_main_stat_value(Rarity::five_star, StatType::atk_percent, 20), 46.6));
    assert(approx(get_main_stat_value(Rarity::five_star, StatType::def_percent, 20), 58.3));
    assert(approx(get_main_stat_value(Rarity::five_star, StatType::elemental_mastery, 20), 186.5));
    assert(approx(get_main_stat_value(Rarity::five_star, StatType::energy_recharge, 20), 51.8));
    assert(approx(get_main_stat_value(Rarity::five_star, StatType::crit_rate, 20), 31.1));
    assert(approx(get_main_stat_value(Rarity::five_star, StatType::crit_dmg, 20), 62.2));
    assert(approx(get_main_stat_value(Rarity::five_star, StatType::healing_bonus, 20), 35.9));
    assert(approx(get_main_stat_value(Rarity::five_star, StatType::pyro_dmg, 20), 46.6));
    assert(approx(get_main_stat_value(Rarity::five_star, StatType::hydro_dmg, 20), 46.6));
    assert(approx(get_main_stat_value(Rarity::five_star, StatType::cryo_dmg, 20), 46.6));
    assert(approx(get_main_stat_value(Rarity::five_star, StatType::electro_dmg, 20), 46.6));
    assert(approx(get_main_stat_value(Rarity::five_star, StatType::anemo_dmg, 20), 46.6));
    assert(approx(get_main_stat_value(Rarity::five_star, StatType::geo_dmg, 20), 46.6));
    assert(approx(get_main_stat_value(Rarity::five_star, StatType::dendro_dmg, 20), 46.6));
    assert(approx(get_main_stat_value(Rarity::five_star, StatType::physical_dmg, 20), 58.3));

    // max substat rolls
    assert(approx(get_substat_values(StatType::hp)[3], 298.75));
    assert(approx(get_substat_values(StatType::atk)[3], 19.45));
    assert(approx(get_substat_values(StatType::def)[3], 23.15));
    assert(approx(get_substat_values(StatType::hp_percent)[3], 5.83));
    assert(approx(get_substat_values(StatType::atk_percent)[3], 5.83));
    assert(approx(get_substat_values(StatType::def_percent)[3], 7.29));
    assert(approx(get_substat_values(StatType::elemental_mastery)[3], 23.31));
    assert(approx(get_substat_values(StatType::energy_recharge)[3], 6.48));
    assert(approx(get_substat_values(StatType::crit_rate)[3], 3.89));
    assert(approx(get_substat_values(StatType::crit_dmg)[3], 7.77));

    assert(approx(MAIN_STAT_SCALE, 8.0));
}

// TEST: A max CRIT Rate roll and a max CRIT DMG roll score equally
void test_crit_roll_score_equally()
{
    Artifact a = make_artifact(ArtifactSlot::flower, StatType::hp);
    add_substat(a, StatType::crit_rate, RollQuality::high);
    add_substat(a, StatType::crit_dmg, RollQuality::high);

    StatBlock weights = {};
    weights[StatType::crit_rate] = 1.0;
    weights[StatType::crit_dmg] = 1.0;

    assert(approx(score_artifact(a, weights), 2.0));
}

// TEST: A mediocre artifact with the correct main stat should be preferred over a different artifact with good substats
void test_artifact_main_stat_preference()
{
    // Correct main stat
    Artifact a = make_artifact(ArtifactSlot::goblet, StatType::electro_dmg);
    add_substat(a, StatType::hp, RollQuality::low, 3);
    add_substat(a, StatType::def, RollQuality::low, 3);
    add_substat(a, StatType::energy_recharge, RollQuality::low, 1);
    add_substat(a, StatType::def_percent, RollQuality::low, 1);

    // Wrong main stat
    Artifact b = make_artifact(ArtifactSlot::goblet, StatType::hp_percent);
    add_substat(b, StatType::crit_rate, RollQuality::high, 3);
    add_substat(b, StatType::crit_dmg, RollQuality::high, 3);
    add_substat(b, StatType::elemental_mastery, RollQuality::high, 1);
    add_substat(b, StatType::atk_percent, RollQuality::high, 1);

    StatBlock weights = {};
    weights[StatType::crit_rate] = 1.0;
    weights[StatType::crit_dmg] = 1.0;
    weights[StatType::atk_percent] = 0.8;
    weights[StatType::electro_dmg] = 1.0;
    weights[StatType::elemental_mastery] = 0.5;

    assert(score_artifact(a, weights) > score_artifact(b, weights));
}

// TEST: With no substats, goblets rank purely by main stat weight
// For a character with these weights:
// Electro DMG% (1.0) > ATK% (0.8) > HP% (0.0)
void test_main_stats_rank_by_weight()
{
    Artifact a = make_artifact(ArtifactSlot::goblet, StatType::electro_dmg);
    Artifact b = make_artifact(ArtifactSlot::goblet, StatType::atk_percent);
    Artifact c = make_artifact(ArtifactSlot::goblet, StatType::hp_percent);

    StatBlock weights = {};
    weights[StatType::atk_percent] = 0.8;
    weights[StatType::electro_dmg] = 1.0;

    double electro = score_artifact(a, weights);
    double atk = score_artifact(b, weights);
    double hp = score_artifact(c, weights);

    assert(approx(electro, 8.0));
    assert(approx(atk, 6.4));
    assert(approx(hp, 0.0));

    assert(electro > atk);
    assert(atk > hp);
}

int main()
{
    test_one_max_substat_scores_exactly_one();
    test_zero_weights_scores_zero();
    test_max_main_stat_scores_exactly_main_stat_scale();
    test_known_game_values();
    test_crit_roll_score_equally();
    test_artifact_main_stat_preference();
    test_main_stats_rank_by_weight();
    std::cout << "All tests passed" << '\n';
    return 0;
}

