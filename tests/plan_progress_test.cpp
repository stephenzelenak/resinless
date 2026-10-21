#include "character.h"
#include "error.h"

#include <cassert>
#include <cstdint>
#include <print>

constexpr int SET_A = 0;
constexpr int SET_B = 1;

using namespace genshin;

// TEST: plan_progress credits at most `required` pieces per set, so a fifth
// piece of a 4pc set or a 2pc+2pc split never counts as 4pc progress.
int main()
{
    try
    {
        SetPieceCounts counts;
        std::vector<std::pair<uint16_t, int>> plan;

        // TEST: Wants 2pc-2pc, has 3pc-1pc
        counts.entries[0] = {SET_A, 3};
        counts.entries[1] = {SET_B, 1};
        counts.size = 2;
        plan = {{SET_A, 2}, {SET_B, 2}};
        assert(plan_progress(counts, plan) == 3);

        // TEST: Wants 2pc-2pc, has 2pc-2pc
        counts.entries[0] = {SET_A, 2};
        counts.entries[1] = {SET_B, 2};
        counts.size = 2;
        plan = {{SET_A, 2}, {SET_B, 2}};
        assert(plan_progress(counts, plan) == 4);

        // TEST: Wants 2pc-2pc, has 0pc-0pc
        counts.entries[0] = {SET_A, 0};
        counts.entries[1] = {SET_B, 0};
        counts.size = 0;
        plan = {{SET_A, 2}, {SET_B, 2}};
        assert(plan_progress(counts, plan) == 0);

        // TEST: Wants 4pc, has 2pc-2pc
        counts.entries[0] = {SET_A, 2};
        counts.entries[1] = {SET_B, 2};
        counts.size = 2;
        plan = {{SET_A, 4}};
        assert(plan_progress(counts, plan) == 2);

        // TEST: Wants 4pc, has 4pc
        counts.entries[0] = {SET_A, 4};
        counts.size = 1;
        plan = {{SET_A, 4}};
        assert(plan_progress(counts, plan) == 4);

        // TEST: Wants 4pc, has 5pc
        counts.entries[0] = {SET_A, 5};
        plan = {{SET_A, 4}};
        counts.size = 1;
        assert(plan_progress(counts, plan) == 4);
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
