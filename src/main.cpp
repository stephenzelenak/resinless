#include "artifact.h"
#include "artifact_set.h"
#include "build.h"
#include "character.h"
#include "constants.h"
#include "domain.h"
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

    std::expected<std::vector<ArtifactSet>, std::string> artifact_sets = load_artifact_sets();
    if (!artifact_sets)
    {
        std::cerr << "Error: could not load artifact sets: " << artifact_sets.error() << '\n';
        return EXIT_FAILURE;
    }

    std::expected<std::vector<Build>, std::string> builds = load_builds();
    if (!builds)
    {
        std::cerr << "Error: could not load builds: " << builds.error() << '\n';
        return EXIT_FAILURE;
    }

    std::expected<std::vector<Weapon>, std::string> weapons = load_weapons();
    if (!weapons)
    {
        std::cerr << "Error: could not load weapons: " << weapons.error() << '\n';
        return EXIT_FAILURE;
    }

    // TEST:
    // Run a user-specified domain a user-specified number of times
    // Equip the artifacts on Keqing and print her artifacts at the end
    std::string character_id(argv[1]);
    std::expected<std::vector<Character>, std::string> characters = load_characters();
    if (!characters)
    {
        std::cerr << "Error: could not load characters: " << characters.error() << '\n';
        return EXIT_FAILURE;
    }

    std::optional<Character> character = find_character_by_id(characters.value(), character_id);
    if (!character)
    {
        std::cerr << "Error: could not load character: " << character_id << '\n';
        return EXIT_FAILURE;
    }

    std::string selected_build_name = argv[2];
    std::optional<Build> character_build = find_build(builds.value(), character->id, selected_build_name);
    if (!character_build)
    {
        std::vector<Build> tag_matches = find_builds_by_tag(builds.value(), character->id, selected_build_name);
        if (tag_matches.size() == 1)
        {
            character_build = tag_matches.front();
            std::cout << "Matched tag \"" << selected_build_name << "\" -> " << character_build->name << '\n';
        }
        else if (tag_matches.empty())
        {
            std::cerr << "No build \"" << selected_build_name << "\" for " << character_id << ". Available builds:\n";
            for (const auto& build : builds.value())
            {
                if (build.character_id == character->id)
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

    std::optional<Weapon> weapon = find_weapon_by_id(weapons.value(), character_build->weapon);
    if (!weapon)
    {
        std::cerr << "Error: could not find weapon: " << character_build->weapon << '\n';
        return EXIT_FAILURE;
    }

    if (weapon->type != character->weapon_type)
    {
        std::cerr << "Error: weapon type mismatch: " << character->name << " cannot wield " << weapon->name << " ("
                  << weapon_type_to_string(weapon->type) << ")" << '\n';
        return EXIT_FAILURE;
    }

    character->weapon = *weapon;

    std::expected<uint16_t, std::string> selected_artifact_set_index =
        find_set_index(*artifact_sets, character_build.value().farm_set);
    if (!selected_artifact_set_index)
    {
        std::cerr << selected_artifact_set_index.error() << '\n';
        return EXIT_FAILURE;
    }

    size_t number_of_runs = 0;
    const char* runs_arg = argv[3];
    auto [ptr, ec] = std::from_chars(runs_arg, runs_arg + std::strlen(runs_arg), number_of_runs);
    if (ec != std::errc{} || *ptr != '\0')
    {
        std::cerr << "Error: number of runs must be a positive integer, got: " << runs_arg << '\n';
        return EXIT_FAILURE;
    }

    ResinPool resin_pool;

    std::expected<std::vector<Domain>, std::string> domains = load_domains(*artifact_sets);
    if (!domains)
    {
        std::cerr << "Error: could not load domains" << '\n';
        return EXIT_FAILURE;
    }

    std::optional<Domain> domain_to_run = find_domain_by_set_id(domains.value(), *selected_artifact_set_index);
    if (!domain_to_run)
    {
        std::cerr << "Error: could not find domain" << '\n';
        return EXIT_FAILURE;
    }

    std::cout << "Starting simulation for character " << character->name << '\n';
    print_character_stats(*character, *artifact_sets);

    // main farming loop
    std::cout << "Running " << character->name << " (" << character_build->name << ")" << '\n';
    for (size_t i = 0; i < number_of_runs; ++i)
    {
        std::array<std::optional<Artifact>, 2> artifact_drops = run_domain(*domain_to_run, resin_pool);
        for (std::optional<Artifact>& drop : artifact_drops)
        {
            if (!drop)
            {
                continue;
            }

            ArtifactSlot drop_slot = drop->slot;
            size_t slot_index = static_cast<size_t>(drop_slot);
            std::optional<Artifact> saved_artifact = character->artifact_slots[slot_index];

            level_artifact_to_20(*drop);

            double current_score = score_build(*character, character_build->stat_weights, *artifact_sets);
            character->artifact_slots[slot_index] = *drop;
            double new_score = score_build(*character, character_build->stat_weights, *artifact_sets);

            if (new_score > current_score)
            {
                equip_artifact(*character, *drop);
                SZ_DBG("[Run %zu] Upgrade: %s (%.2f -> %.2f)", i, artifact_slot_to_string(drop_slot).c_str(),
                       current_score, new_score);
            }
            else
            {
                character->artifact_slots[slot_index] = saved_artifact;
            }
        }
    }

    for (const auto& artifact_slot : character->artifact_slots)
    {
        if (artifact_slot.has_value())
        {
            print_artifact(artifact_slot.value());
        }
    }

    print_character_stats(*character, *artifact_sets);

    return 0;
}

