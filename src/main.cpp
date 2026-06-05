#include "artifact.h"
#include "character.h"
#include "constants.h"
#include "domain.h"
#include "resin.h"

#include "szlib.h"

#include <cstdlib>
#include <iostream>
#include <string>

int main(int argc, char* argv[])
{
    using namespace genshin;

    if (argc != 4)
    {
        std::cerr << "Usage: ./resinless [character_id] [artifact_set_id] [number of runs]" << std::endl;
        return EXIT_FAILURE;
    }

    // TEST:
    // Run a user-specified domain a user-specified number of times
    // Equip the artifacts on Keqing and print her artifacts at the end
    // argv[2] = Domain set
    // argv[3] = number of times

    std::string character_id(argv[1]);
    std::expected<std::vector<Character>, std::string> characters = load_characters();
    if (!characters)
    {
        std::cerr << "Error: could not load characters" << std::endl;
        return EXIT_FAILURE;
    }

    std::optional<Character> character = find_character_by_id(characters.value(), character_id);
    if (!character)
    {
        std::cerr << "Error: could not load character: " << character_id << std::endl;
        return EXIT_FAILURE;
    }

    std::string selected_artifact_set = argv[2];
    size_t number_of_runs = std::stoul(argv[3]);
    ResinPool resin_pool;

    std::expected<std::vector<Domain>, std::string> domains = load_domains();
    if (!domains)
    {
        std::cerr << "Error: could not load domains" << std::endl;
        return EXIT_FAILURE;
    }

    std::optional<Domain> domain_to_run = find_domain_by_set_id(domains.value(), selected_artifact_set);
    if (!domain_to_run)
    {
        std::cerr << "Error: could not find domain" << std::endl;
        return EXIT_FAILURE;
    }

    print_character_stats(*character);

    for (size_t i = 0; i < number_of_runs; ++i)
    {
        std::array<std::optional<Artifact>, 2> artifact_drops = run_domain(*domain_to_run, resin_pool);

        for (const auto& drops : artifact_drops)
        {
            if (drops.has_value())
            {
                equip_artifact(*character, *drops);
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

