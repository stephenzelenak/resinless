#include "build.h"

#include "error.h"

#include <cassert>
#include <cstdlib>
#include <optional>
#include <print>

using namespace genshin;

// TEST: find_build is scoped to character_id. Build names are shared across characters,
// so a lookup must not return a different character's build with the same name.
int main()
{
    try
    {
        std::vector<Build> test_builds = {};
        test_builds.push_back({.character_id = "xingqiu",
                               .name = "vaporize_off_field",
                               .aliases = {"vape_off_field"},
                               .tags = {"off_field", "sub_dps", "support"},
                               .weapon = "favonius_sword",
                               .farm_set = "emblem_of_severed_fate",
                               .set_plan = {},
                               .stat_weights = {}});

        test_builds.push_back({.character_id = "xiangling",
                               .name = "vaporize_off_field",
                               .aliases = {"vape_off_field", "xiangling_test"},
                               .tags = {"off_field", "sub_dps"},
                               .weapon = "the_catch",
                               .farm_set = "emblem_of_severed_fate",
                               .set_plan = {},
                               .stat_weights = {}});

        // TEST: Xingqiu lookup
        std::optional<Build> xingqiu_build = find_build(test_builds, "xingqiu", "vaporize_off_field");
        if (!xingqiu_build)
        {
            assert(false && "Could not find build");
        }

        assert(xingqiu_build->character_id == "xingqiu" && "Failed to match build to the correct character");

        // TEST: Xiangling lookup
        std::optional<Build> xiangling_build = find_build(test_builds, "xiangling", "vaporize_off_field");
        if (!xiangling_build)
        {
            assert(false && "Could not find build");
        }

        assert(xiangling_build->character_id == "xiangling" && "Failed to match build to the correct character");

        // TEST: Find build by alias
        std::optional<Build> alias_lookup = find_build(test_builds, "xingqiu", "vape_off_field");
        assert(alias_lookup.has_value() && "Failed to match build by alias");

        // TEST: A build name that matches for no character returns a nullopt
        std::optional<Build> no_match = find_build(test_builds, "xingqiu", "this_does_not_match");
        assert(!no_match.has_value() && "Failed to return std::nullopt for a build name that does not exist");

        // TEST: A build name that matches for a different character returns a nullopt
        std::optional<Build> wrong_match = find_build(test_builds, "xingqiu", "xiangling_test");
        assert(!wrong_match.has_value() &&
               "Failed to return std::nullopt for a build name that matches a different character");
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
