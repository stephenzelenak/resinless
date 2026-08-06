#include "artifact_set.h"
#include "build.h"
#include "character.h"
#include "error.h"
#include "weapon.h"

#include <cassert>
#include <cstdlib>
#include <iostream>
#include <string>

using namespace genshin;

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
                std::cerr << label << ": unknown character_id\n";
                errors++;
                continue; // can't check weapon-type compatibility without the character
            }

            std::optional<Weapon> weapon = find_weapon_by_id(weapons.value(), build.weapon);
            if (!weapon)
            {
                std::cerr << label << ": unknown weapon \"" << build.weapon << "\"\n";
                errors++;
            }
            else if (weapon->type != character->weapon_type)
            {
                std::cerr << label << ": weapon \"" << build.weapon << "\" type does not match character\n";
                errors++;
            }

            std::expected<uint16_t, std::string> set_index = find_set_index(sets.value(), build.farm_set);
            if (!set_index)
            {
                std::cerr << label << ": unknown farm_set \"" << build.farm_set << "\"\n";
                errors++;
            }
        }

        if (errors > 0)
        {
            std::cerr << errors << " build data error(s)\n";
            assert(false && "build data cross-check failed");
        }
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

    std::cout << "All tests passed" << '\n';
    return 0;
}
