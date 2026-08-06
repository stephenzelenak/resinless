#include "artifact.h"

#include "error.h"
#include "genshin_types.h"

#include <cassert>
#include <cmath>
#include <cstdlib>
#include <iostream>

using namespace genshin;

struct ExpectedCount
{
    StatType stat;
    size_t expected;
};

// Expected substat counts for 100,000 five-star flowers
// leveled to +20, based on known substat weights
constexpr ExpectedCount expected_count[] = {{.stat = StatType::hp, .expected = 0},
                                            {.stat = StatType::atk, .expected = 57764},
                                            {.stat = StatType::def, .expected = 57764},
                                            {.stat = StatType::hp_percent, .expected = 43214},
                                            {.stat = StatType::atk_percent, .expected = 43214},
                                            {.stat = StatType::def_percent, .expected = 43214},
                                            {.stat = StatType::elemental_mastery, .expected = 43214},
                                            {.stat = StatType::energy_recharge, .expected = 43214},
                                            {.stat = StatType::crit_rate, .expected = 34201},
                                            {.stat = StatType::crit_dmg, .expected = 34201}};

// TEST: Generate 100,000 flowers and check each substat's frequency against the expected distribution
void test_substat_distribution()
{
    size_t i = 0;
    std::array<size_t, 20> counts = {};

    do
    {
        Artifact a = generate_artifact(Rarity::five_star);
        if (a.main_stat != StatType::hp)
            continue;

        i++;

        level_artifact_to_20(a);
        for (size_t j = 0; j < a.substat_count; ++j)
        {
            counts[static_cast<size_t>(a.substats[j].stat)]++;
        }
    } while (i < 100000);

    for (const auto& [stat, expected] : expected_count)
    {
        size_t count = counts[static_cast<size_t>(stat)];
        if (stat == StatType::hp)
        {
            assert(count == 0);
            continue;
        }
        assert(count >= (expected * 0.97) && count <= (expected * 1.03));
    }
}

int main()
{
    try
    {
        test_substat_distribution();
        std::cout << "All tests passed" << '\n';
    }
    catch (const Error& e)
    {
        std::cerr << "Error: " << e.what() << '\n';
        std::cerr << e.trace() << '\n';
        return EXIT_FAILURE;
    }
    catch (const std::exception& e)
    {
        std::cerr << "Unexpected error: " << e.what() << '\n';
        return EXIT_FAILURE;
    }
    return 0;
}

