// resinless - simulates Genshin Impact artifact farming to show what a build becomes after N domain runs

#include "args.h"
#include "artifact.h"
#include "artifact_set.h"
#include "build.h"
#include "character.h"
#include "domain.h"
#include "error.h"
#include "resin.h"
#include "rng.h"
#include "score.h"
#include "szlib.h"
#include "utils.h"
#include "weapon.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <format>
#include <locale>
#include <print>
#include <ranges>
#include <string>

int main(int argc, char* argv[])
{
    using namespace genshin;

    auto args = std::ranges::subrange(argv + 1, argv + argc);

    if (args.empty())
    {
        print_help();
        return EXIT_FAILURE;
    }

    if (std::ranges::any_of(args, [](std::string_view arg) { return arg == "--help" || arg == "-h"; }))
    {
        print_help();
        return EXIT_SUCCESS;
    }

    if (std::ranges::any_of(args, [](std::string_view arg) { return arg == "--version" || arg == "-V"; }))
    {
        std::println("resinless {}", RESINLESS_VERSION);
        return EXIT_SUCCESS;
    }

    std::expected<Args, std::string> parsed = parse_args(args);
    if (!parsed)
    {
        std::println(stderr, "{}", parsed.error());
        std::println(stderr, "Try 'resinless --help' for more information.");
        return EXIT_FAILURE;
    }
    const Args& parsed_args = *parsed;

    const auto default_seed = static_cast<uint32_t>(
        std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count());

    const uint32_t seed = parsed_args.seed.value_or(default_seed);
    seed_rng(seed);

    try
    {
        const std::vector<ArtifactSet> artifact_sets = unwrap(load_artifact_sets(), "Could not load artifact sets");
        const std::vector<Build> builds = unwrap(load_builds(), "Could not load builds");
        const std::vector<Weapon> weapons = unwrap(load_weapons(), "Could not load weapons");
        const std::vector<Character> characters = unwrap(load_characters(), "Could not load characters");

        // TEST:
        // Run a user-specified domain a user-specified number of times
        // Equip the artifacts on the character and print equipped artifacts at the end
        Character character = unwrap(find_character_by_id(characters, parsed_args.character_id),
                                     std::format("Could not load character {}", parsed_args.character_id));

        const std::string& selected_build_name = parsed_args.build_name;
        std::optional<Build> character_build = find_build(builds, character.id, selected_build_name);
        if (!character_build)
        {
            std::vector<Build> tag_matches = find_builds_by_tag(builds, character.id, selected_build_name);
            if (tag_matches.size() == 1)
            {
                character_build = tag_matches.front();
                std::println("Matched tag \"{}\" -> {}", selected_build_name, character_build->name);
            }
            else if (tag_matches.empty())
            {
                std::println(stderr, "No build \"{}\" for {}", selected_build_name, parsed_args.character_id);
                std::println(stderr, "Available builds:");
                for (const auto& build : builds)
                {
                    if (build.character_id == parsed_args.character_id)
                    {
                        std::println(stderr, "  {}", build.name);
                    }
                }
                return EXIT_FAILURE;
            }
            else // 2+ matches
            {
                std::println(stderr, "Did you mean:");
                for (const auto& build : tag_matches)
                {
                    std::println(stderr, "  {}", build.name);
                }
                return EXIT_FAILURE;
            }
        }

        if (parsed_args.weapon_override)
        {
            character_build->weapon = *parsed_args.weapon_override;
        }

        Weapon weapon = unwrap(find_weapon_by_id(weapons, character_build->weapon),
                               std::format("Could not find weapon {}", character_build->weapon));

        ensure(weapon.type == character.weapon_type,
               std::format("Weapon type mismatch: {} cannot wield {} ({})", character.name, weapon.name,
                           weapon_type_to_string(weapon.type)));

        character.weapon = std::move(weapon);

        const uint16_t selected_artifact_set_index =
            unwrap(find_set_index(artifact_sets, character_build->farm_set), "Could not find set index");

        std::vector<std::pair<uint16_t, int>> set_plan = {};
        for (const auto& [set_id, required] : character_build->set_plan)
        {
            const uint16_t index =
                unwrap(find_set_index(artifact_sets, set_id), std::format("Unknown set \"{}\" in set_plan", set_id));
            set_plan.push_back({index, required});
        }

        ResinPool resin_pool;

        const std::vector<Domain> domains = unwrap(load_domains(artifact_sets), "Could not load domains");

        const Domain domain_to_run =
            unwrap(find_domain_by_set_id(domains, selected_artifact_set_index), "Could not find domain");

        std::println("Starting simulation for {} \"{}\" (seed: {})\n", character.name, character_build->name, seed);
        print_character_stats(character, artifact_sets);

        auto evaluate_build = [&]() -> std::pair<int, double> {
            const SetPieceCounts set_pieces = count_set_pieces(character);
            return {plan_progress(set_pieces, set_plan),
                    score_build(character, character_build->stat_weights, artifact_sets, set_pieces)};
        };

#if SZ_DEBUG
        const std::locale locale("");
#endif

        // main farming loop
        std::pair<int, double> current = evaluate_build();
        for (size_t i = 0; i < parsed_args.runs; ++i)
        {
            std::array<std::optional<Artifact>, 2> artifact_drops = run_domain(domain_to_run, resin_pool);
            for (std::optional<Artifact>& drop : artifact_drops)
            {
                if (!drop)
                {
                    continue;
                }

                const ArtifactSlot drop_slot = drop->slot;
                const size_t slot_index = static_cast<size_t>(drop_slot);
                const std::optional<Artifact> saved_artifact = character.artifact_slots[slot_index];

                level_artifact_to_max(*drop);

                equip_artifact(character, *drop);
                const std::pair<int, double> candidate = evaluate_build();

                if (candidate > current)
                {
#if SZ_DEBUG
                    std::string formatted_run_number = std::format(locale, "{:L}", i);
                    SZ_DBG("[Run %s] Upgrade: %s (%.2f -> %.2f) (plan progress: %d -> %d)",
                           formatted_run_number.c_str(), artifact_slot_to_string(drop_slot).c_str(), current.second,
                           candidate.second, current.first, candidate.first);
#endif
                    current = candidate;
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
                print_artifact(*artifact_slot, artifact_sets);
            }
        }

        print_character_stats(character, artifact_sets);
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

    return 0;
}
