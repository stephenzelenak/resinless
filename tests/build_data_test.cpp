#include "artifact_set.h"
#include "build.h"
#include "character.h"
#include "error.h"
#include "weapon.h"

#include <cassert>
#include <cstdlib>
#include <print>
#include <string>

using namespace genshin;

constexpr int MAX_SET_PLAN_PIECES = 5;

// TEST: Every build's character_id, weapon, and farm_set resolve against the
// catalogs, and the build's weapon type matches the character's weapon type.
// Guards the JSON data the way substat_distribution_test guards the stat system:
// regenerating weapons.json / editing builds.json can silently drift these refs.
int main()
{
    try
    {
        std::expected<std::vector<ArtifactSet>, std::string> sets = load_artifact_sets();
        assert(sets && "failed to load artifact sets");

        std::expected<std::vector<Weapon>, std::string> weapons = load_weapons();
        assert(weapons && "failed to load weapons");

        std::expected<std::vector<Character>, std::string> characters = load_characters();
        assert(characters && "failed to load characters");

        std::expected<std::vector<Build>, std::string> builds = load_builds();
        assert(builds && "failed to load builds");

        int errors = 0;
        for (const auto& build : builds.value())
        {
            const std::string label = build.character_id + " \"" + build.name + "\"";

            std::optional<Character> character = find_character_by_id(characters.value(), build.character_id);
            if (!character)
            {
                std::println(stderr, "{}: unknown character_id", label);
                errors++;
                continue; // can't check weapon-type compatibility without the character
            }

            std::optional<Weapon> weapon = find_weapon_by_id(weapons.value(), build.weapon);
            if (!weapon)
            {
                std::println(stderr, "{}: unknown weapon \"{}\"", label, build.weapon);
                errors++;
            }
            else if (weapon->type != character->weapon_type)
            {
                std::println(stderr, "{}: weapon type \"{}\" does not match character", label, build.weapon);
                errors++;
            }

            std::expected<uint16_t, std::string> set_index = find_set_index(sets.value(), build.farm_set);
            if (!set_index)
            {
                std::println(stderr, "{}: unknown farm_set \"{}\"", label, build.farm_set);
                errors++;
            }

            int plan_pieces = 0;
            for (const auto& [set, count] : build.set_plan)
            {
                if (count < 1)
                {
                    std::println(stderr, "{}: set plan \"{}\" has invalid piece count: {}", label, set, count);
                    errors++;
                }
                std::expected<uint16_t, std::string> plan_set_index = find_set_index(sets.value(), set);
                if (!plan_set_index)
                {
                    std::println(stderr, "{}: unknown set_plan \"{}\"", label, set);
                    errors++;
                }
                plan_pieces += count;
            }
            if (plan_pieces > MAX_SET_PLAN_PIECES)
            {
                std::println(stderr, "{}: set_plan asks for {} pieces, max is {}", label, plan_pieces,
                             MAX_SET_PLAN_PIECES);
                errors++;
            }
        }

        if (errors > 0)
        {
            std::println(stderr, "{} build data error(s)", errors);
            assert(false && "build data cross-check failed");
        }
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
