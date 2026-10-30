#include "artifact.h"
#include "artifact_set.h"
#include "character.h"
#include "error.h"
#include "genshin_types.h"
#include "score.h"
#include "weapon.h"

#include <cassert>
#include <cmath>
#include <cstdlib>
#include <print>
#include <vector>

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

// TEST: A build with a two-piece bonus should score higher than an identical build without a bonus,
// assumming the character's stat weights prefer the two-piece bonus effect
void test_2pc_bonus_scores_higher()
{
    constexpr int SET_2PC_BONUS = 0;
    constexpr int SET_NO_BONUS = 1;

    Character keqing = {};
    ArtifactSet set_two_pc = {};
    ArtifactSet set_no_bonus = {};

    StatBlock weights = {};
    weights[StatType::electro_dmg] = 1.0;

    StatBlock tf_bonus;
    tf_bonus[StatType::electro_dmg] = 15;

    set_two_pc.two_pc_stats = tf_bonus;

    std::vector<ArtifactSet> test_sets;
    test_sets.push_back(set_two_pc);
    test_sets.push_back(set_no_bonus);

    Artifact flower = {.substats = {},
                       .set_index = SET_2PC_BONUS,
                       .rarity = Rarity::five_star,
                       .slot = ArtifactSlot::flower,
                       .main_stat = StatType::hp};

    Artifact feather = {.substats = {},
                        .set_index = SET_2PC_BONUS,
                        .rarity = Rarity::five_star,
                        .slot = ArtifactSlot::feather,
                        .main_stat = StatType::atk};

    equip_artifact(keqing, flower);
    equip_artifact(keqing, feather);

    double score_pair_active = score_build(keqing, weights, test_sets, count_set_pieces(keqing));

    keqing.artifact_slots[static_cast<uint8_t>(ArtifactSlot::flower)]->set_index = SET_NO_BONUS;
    double score_pair_broken = score_build(keqing, weights, test_sets, count_set_pieces(keqing));

    keqing.artifact_slots[static_cast<uint8_t>(ArtifactSlot::feather)]->set_index = SET_NO_BONUS;
    double score_pair_unmodeled = score_build(keqing, weights, test_sets, count_set_pieces(keqing));

    assert(score_pair_active > score_pair_unmodeled);
    assert(score_pair_active - score_pair_unmodeled ==
           15.0 / get_main_stat_value(Rarity::five_star, StatType::electro_dmg, 20) * MAIN_STAT_SCALE);
    assert(score_pair_broken == score_pair_unmodeled);
}

// TEST: A build with high stats and no two-piece bonus should out-score a bad build with a two-piece bonus
void test_raw_stats_outweigh_2pc_bonus_effect()
{
    constexpr int SET_2PC_BONUS = 0;
    constexpr int SET_NO_BONUS = 1;

    Character keqing = {};
    ArtifactSet set_two_pc = {};
    ArtifactSet set_no_bonus = {};

    StatBlock weights = {};
    weights[StatType::electro_dmg] = 1.0;
    weights[StatType::crit_dmg] = 1.0;

    StatBlock tf_bonus;
    tf_bonus[StatType::electro_dmg] = 15;

    set_two_pc.two_pc_stats = tf_bonus;

    std::vector<ArtifactSet> test_sets = {};
    test_sets.push_back(set_two_pc);
    test_sets.push_back(set_no_bonus);

    Affix high_substat = {.value = 30, .stat = StatType::crit_dmg};
    Affix low_substat = {.value = 5, .stat = StatType::crit_dmg};

    Artifact feather_two_pc = {.substats = {low_substat},
                               .set_index = SET_2PC_BONUS,
                               .rarity = Rarity::five_star,
                               .slot = ArtifactSlot::feather,
                               .main_stat = StatType::atk,
                               .substat_count = 1};

    Artifact goblet_two_pc = {.substats = {low_substat},
                              .set_index = SET_2PC_BONUS,
                              .rarity = Rarity::five_star,
                              .slot = ArtifactSlot::goblet,
                              .main_stat = StatType::electro_dmg,
                              .substat_count = 1};

    Artifact feather_no_bonus = {.substats = {low_substat},
                                 .set_index = SET_NO_BONUS,
                                 .rarity = Rarity::five_star,
                                 .slot = ArtifactSlot::feather,
                                 .main_stat = StatType::atk,
                                 .substat_count = 1};

    Artifact goblet_no_bonus = {.substats = {high_substat},
                                .set_index = SET_NO_BONUS,
                                .rarity = Rarity::five_star,
                                .slot = ArtifactSlot::goblet,
                                .main_stat = StatType::electro_dmg,
                                .substat_count = 1};

    equip_artifact(keqing, feather_two_pc);
    equip_artifact(keqing, goblet_two_pc);
    const SetPieceCounts two_pc_sets = count_set_pieces(keqing);
    double two_pc_score = score_build(keqing, weights, test_sets, two_pc_sets);

    equip_artifact(keqing, feather_no_bonus);
    equip_artifact(keqing, goblet_no_bonus);
    const SetPieceCounts no_bonus_sets = count_set_pieces(keqing);
    double no_bonus_score = score_build(keqing, weights, test_sets, no_bonus_sets);

    assert(no_bonus_score > two_pc_score);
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

// TEST: The value of CRIT Rate over cap removed is correct
void test_crit_rate_over_cap()
{
    std::vector<ArtifactSet> test_sets(1);

    Character vesna = {};
    vesna.ascension_stat = {.stat = StatType::crit_rate, .value = 19.2};
    vesna.base_stats[StatType::crit_rate] = 5.0;

    StatBlock weights = {};
    weights[StatType::crit_rate] = 1.0;

    Weapon weapon = {.name = "test", .id = "test", .secondary_stat = StatType::crit_rate, .secondary_stat_value = 33.1};
    vesna.weapon = weapon;

    Artifact circlet = make_artifact(ArtifactSlot::circlet, StatType::crit_rate);
    Artifact flower = make_artifact(ArtifactSlot::flower, StatType::hp);
    add_substat(flower, StatType::crit_rate, RollQuality::high, 6);

    const double artifact_crit = circlet.main_stat_value + flower.substats[0].value;
    const double over_cap = 19.2 + 5.0 + 33.1 + artifact_crit - 100;

    equip_artifact(vesna, circlet);
    equip_artifact(vesna, flower);

    double expected = score_artifact(circlet, weights) + score_artifact(flower, weights) -
                      (over_cap / get_substat_values(StatType::crit_rate)[3]);
    assert(approx(score_build(vesna, weights, test_sets, count_set_pieces(vesna)), expected));
}

// TEST: CRIT Rate removal is limited to what the artifacts contributed
void test_crit_rate_over_cap_from_character_only()
{
    std::vector<ArtifactSet> test_sets(1);

    Character vesna = {};
    vesna.base_stats[StatType::crit_rate] = 80.0;

    StatBlock weights = {};
    weights[StatType::crit_rate] = 1.0;

    Weapon weapon = {.name = "test", .id = "test", .secondary_stat = StatType::crit_rate, .secondary_stat_value = 33.1};
    vesna.weapon = weapon;

    // character is at 113.1 before any artifacts
    Artifact flower = make_artifact(ArtifactSlot::flower, StatType::hp);
    add_substat(flower, StatType::crit_rate, RollQuality::high, 6);
    equip_artifact(vesna, flower);

    assert(approx(score_build(vesna, weights, test_sets, count_set_pieces(vesna)), 0.0));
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
    try
    {
        test_one_max_substat_scores_exactly_one();
        test_zero_weights_scores_zero();
        test_max_main_stat_scores_exactly_main_stat_scale();
        test_2pc_bonus_scores_higher();
        test_raw_stats_outweigh_2pc_bonus_effect();
        test_known_game_values();
        test_crit_roll_score_equally();
        test_crit_rate_over_cap();
        test_crit_rate_over_cap_from_character_only();
        test_artifact_main_stat_preference();
        test_main_stats_rank_by_weight();
    }
    catch (const Error& e)
    {
        std::println(stderr, "Error: {}", e.what());

#if RESINLESS_HAS_STACKTRACE
        std::println(stderr, "{}", e.trace());
#endif

        return EXIT_FAILURE;
    }
    catch (const std::exception& e)
    {
        std::println(stderr, "Unexpected error: {}", e.what());
        return EXIT_FAILURE;
    }

    std::println("All tests passed");
    return 0;
}
