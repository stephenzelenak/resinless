#include "artifact.h"
#include "artifact_set.h"
#include "build.h"
#include "character.h"
#include "constants.h"
#include "domain.h"
#include "resin.h"

#include "score.h"
#include "szlib.h"
#include "utils.h"

#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <ostream>
#include <sstream>
#include <string>

int main(int argc, char* argv[])
{
    using namespace genshin;

    if (argc > 1 && strcmp(argv[1], "-v") == 0)
    {
        std::cout << "resinless " << RESINLESS_VERSION << '\n';
        return EXIT_SUCCESS;
    }

    if (argc != 4)
    {
        std::cerr << "Usage: " << argv[0] << " [character_id] [artifact_set_id] [number of runs]" << '\n';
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

    // NOTE:
    // DEBUG OUTPUT: BUILDS
    for (const auto& build : *builds)
    {
        SZ_DBG("Character: %s", build.character_id.c_str());
        SZ_DBG("Team: %s", build.name.c_str());
        SZ_DBG("Stat weights: ");
        for (size_t i = 1; i < build.stat_weights.stats.size(); ++i)
        {
            std::ostringstream output_stream;
            output_stream << "  " << stat_type_to_string(static_cast<StatType>(i)) << " "
                          << build.stat_weights.stats[i];
            std::string output = output_stream.str();
            SZ_DBG("%s", output.c_str());
        }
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

    std::string selected_artifact_set = argv[2];
    std::expected<uint16_t, std::string> selected_artifact_set_index =
        find_set_index(*artifact_sets, selected_artifact_set);
    if (!selected_artifact_set_index)
    {
        std::cerr << selected_artifact_set_index.error() << '\n';
        return EXIT_FAILURE;
    }

    size_t number_of_runs = std::stoul(argv[3]);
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
    print_character_stats(*character);

    std::optional<Build> character_build = find_build_by_character_id(*builds, character_id);

    if (!character_build)
    {
        std::cerr << "Error: could not find build for character: " << character_id << '\n';
        return EXIT_FAILURE;
    }

    // main farming loop
    for (size_t i = 0; i < number_of_runs; ++i)
    {
        std::array<std::optional<Artifact>, 2> artifact_drops = run_domain(*domain_to_run, resin_pool);

        for (std::optional<Artifact>& drop : artifact_drops)
        {
            if (!drop)
                continue;

            double equipped_artifact_score = 0.0;
            ArtifactSlot drop_slot = drop.value().slot;
            size_t slot_index = static_cast<size_t>(drop_slot);

            if (character->artifact_slots[slot_index])
            {
                equipped_artifact_score =
                    score_artifact(*character->artifact_slots[slot_index], character_build->stat_weights);
            }

            level_artifact_to_20(*drop);

            double drop_score = score_artifact(*drop, character_build->stat_weights);
            if (drop_score > equipped_artifact_score)
            {
                SZ_DBG("[Run %zu] Upgrade: %s (%.2f -> %.2f)", i, artifact_slot_to_string(drop_slot).c_str(),
                       equipped_artifact_score, drop_score);
                equip_artifact(*character, std::move(*drop));
            }
        }
    }

    for (size_t i = 0; i < character->artifact_slots.size(); ++i)
    {
        if (character->artifact_slots[i].has_value())
        {
            print_artifact(character->artifact_slots[i].value());
        }
    }

    print_character_stats(*character);

    return 0;
}

