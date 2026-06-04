#include "artifact.h"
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

    if (argc != 3)
    {
        std::cerr << "Usage: ./resinless [artifact_set_id] [number of runs]" << std::endl;
        return EXIT_FAILURE;
    }

    // TEST:
    // Run a user-specified domain a user-specified number of times
    // argv[0] = Domain set
    // argv[1] = number of times

    std::string selected_artifact_set = argv[1];
    size_t number_of_runs = std::stoul(argv[2]);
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

    for (size_t i = 0; i < number_of_runs; ++i)
    {
        std::array<std::optional<Artifact>, 2> artifact_drops = run_domain(domain_to_run.value(), resin_pool);

        for (const auto& drops : artifact_drops)
        {
            if (drops.has_value())
            {
                print_artifact(drops.value());
            }
        }
    }

    return 0;
}

