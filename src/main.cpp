#include "artifact.h"
#include "artifact_set.h"
#include "build.h"
#include "character.h"
#include "constants.h"
#include "domain.h"
#include "error.h"
#include "genshin_types.h"
#include "resin.h"

#include "score.h"
#include "szlib.h"
#include "utils.h"
#include "weapon.h"

#include <array>
#include <charconv>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <ostream>
#include <string>

int main(int argc, char* argv[])
{
    using namespace genshin;

    try
    {
        if (argc > 1 && strcmp(argv[1], "-v") == 0)
        {
            std::cout << "resinless " << RESINLESS_VERSION << '\n';
            return EXIT_SUCCESS;
        }

        if (argc < 4)
        {
            std::cerr << "Usage: " << argv[0] << " [character_id] [build] [number of runs]" << '\n';
            return EXIT_FAILURE;
        }

        auto artifact_sets = unwrap(load_artifact_sets(), "Could not load artifact sets");
        auto builds = unwrap(load_builds(), "Could not load builds");
        auto weapons = unwrap(load_weapons(), "Could not load weapons");

        // TEST:
        // Run a user-specified domain a user-specified number of times
        // Equip the artifacts on Keqing and print her artifacts at the end
        std::string character_id(argv[1]);

        auto characters = unwrap(load_characters(), "Could not load characters");
        auto character =
            unwrap(find_character_by_id(characters, character_id), "Could not load character " + character_id);

        std::string selected_build_name = argv[2];
        std::optional<Build> character_build = find_build(builds, character.id, selected_build_name);
        if (!character_build)
        {
            std::vector<Build> tag_matches = find_builds_by_tag(builds, character.id, selected_build_name);
            if (tag_matches.size() == 1)
            {
                character_build = tag_matches.front();
                std::cout << "Matched tag \"" << selected_build_name << "\" -> " << character_build->name << '\n';
            }
            else if (tag_matches.empty())
            {
                std::cerr << "No build \"" << selected_build_name << "\" for " << character_id
                          << ". Available builds:\n";
                for (const auto& build : builds)
                {
                    if (build.character_id == character.id)
                    {
                        std::cerr << "  " << build.name << '\n';
                    }
                }
                return EXIT_FAILURE;
            }
            else // 2+ matches
            {
                std::cerr << "Did you mean:\n";
                for (const auto& build : tag_matches)
                {
                    std::cerr << "  " << build.name << '\n';
                }
                return EXIT_FAILURE;
            }
        }

        // Check for weapon override
        std::string weapon_override;
        for (int i = 1; i < argc; ++i)
        {
            if (i + 1 < argc)
            {
                if (strcmp(argv[i], "--weapon") == 0)
                {
                    weapon_override = argv[(i + 1)];
                }
            }
        }

        if (!weapon_override.empty())
        {
            character_build->weapon = weapon_override;
        }

        auto weapon = unwrap(find_weapon_by_id(weapons, character_build->weapon),
                             "Could not find weapon " + character_build->weapon);

        ensure(weapon.type == character.weapon_type, "Weapon type mismatch: " + character.name + " cannot wield " +
                                                         weapon.name + " (" + weapon_type_to_string(weapon.type) + ")");

        character.weapon = weapon;

        auto selected_artifact_set_index =
            unwrap(find_set_index(artifact_sets, character_build.value().farm_set), "Could not find set index");

        size_t number_of_runs = 0;
        const char* runs_arg = argv[3];
        auto [ptr, ec] = std::from_chars(runs_arg, runs_arg + std::strlen(runs_arg), number_of_runs);
        ensure(ec == std::errc{} && *ptr == '\0',
               "Number of runs must be a positive integer, got: " + std::string(runs_arg));

        ResinPool resin_pool;

        auto domains = unwrap(load_domains(artifact_sets), "Could not load domains");

        auto domain_to_run =
            unwrap(find_domain_by_set_id(domains, selected_artifact_set_index), "Could not find domain");

        std::cout << "Starting simulation for character " << character.name << '\n';
        print_character_stats(character, artifact_sets);

        // main farming loop
        std::cout << "Running " << character.name << " (" << character_build->name << ")" << '\n';
        for (size_t i = 0; i < number_of_runs; ++i)
        {
            std::array<std::optional<Artifact>, 2> artifact_drops = run_domain(domain_to_run, resin_pool);
            for (std::optional<Artifact>& drop : artifact_drops)
            {
                if (!drop)
                {
                    continue;
                }

                ArtifactSlot drop_slot = drop->slot;
                size_t slot_index = static_cast<size_t>(drop_slot);
                std::optional<Artifact> saved_artifact = character.artifact_slots[slot_index];

                level_artifact_to_20(*drop);

                double current_score = score_build(character, character_build->stat_weights, artifact_sets);
                character.artifact_slots[slot_index] = *drop;
                double new_score = score_build(character, character_build->stat_weights, artifact_sets);

                if (new_score > current_score)
                {
                    equip_artifact(character, *drop);
                    SZ_DBG("[Run %zu] Upgrade: %s (%.2f -> %.2f)", i, artifact_slot_to_string(drop_slot).c_str(),
                           current_score, new_score);
                }
                else
                {
                    character.artifact_slots[slot_index] = saved_artifact;
                }
            }
        }

        for (const auto& artifact_slot : character.artifact_slots)
        {
            if (artifact_slot.has_value())
            {
                print_artifact(artifact_slot.value(), artifact_sets);
            }
        }

        print_character_stats(character, artifact_sets);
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

