#include "artifact.h"

#include "genshin_types.h"

#include <cassert>
#include <cmath>
#include <iostream>

using namespace genshin;

struct ExpectedCount
{
    StatType stat;
    size_t expected;
};

constexpr ExpectedCount expected_count[] = {{StatType::hp, 0},
                                            {StatType::atk, 57764},
                                            {StatType::def, 57764},
                                            {StatType::hp_percent, 43214},
                                            {StatType::atk_percent, 43214},
                                            {StatType::def_percent, 43214},
                                            {StatType::elemental_mastery, 43214},
                                            {StatType::energy_recharge, 43214},
                                            {StatType::crit_rate, 34201},
                                            {StatType::crit_dmg, 34201}};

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
    test_substat_distribution();
    std::cout << "All tests passed" << '\n';
    return 0;
}

