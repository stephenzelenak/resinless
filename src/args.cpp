#include "args.h"

#include <charconv>
#include <cstdint>
#include <cstring>
#include <expected>
#include <format>
#include <print>
#include <ranges>
#include <span>
#include <string_view>
#include <vector>

namespace genshin {

auto parse_args(std::span<const char* const> user_args) -> std::expected<Args, std::string>
{
    Args args;
    std::vector<std::string> positionals = {};

    auto it = std::ranges::begin(user_args);
    auto end = std::ranges::end(user_args);

    while (it != end)
    {
        std::string_view arg = *it;
        if (arg == "--weapon")
        {
            ++it;
            if (it == end)
            {
                return std::unexpected("--weapon requires a value");
            }
            args.weapon_override = *it;
        }
        else if (arg == "--seed")
        {
            ++it;
            if (it == end)
            {
                return std::unexpected("--seed requires a value");
            }
            const char* seed_arg = *it;
            uint32_t seed = 0;
            auto [seed_ptr, seed_ec] = std::from_chars(seed_arg, seed_arg + std::strlen(seed_arg), seed);
            if (seed_ec != std::errc{} || *seed_ptr != '\0')
            {
                return std::unexpected("Seed must be a positive integer, got: " + std::string(seed_arg));
            }
            args.seed = seed;
        }
        else if (arg.starts_with("-"))
        {
            return std::unexpected("Unknown argument: " + std::string(arg));
        }
        else
        {
            positionals.push_back(std::string(arg));
        }
        ++it;
    }
    if (positionals.size() != 3)
    {
        return std::unexpected(std::format("Expected 3 arguments (CHARACTER BUILD RUNS), got {}", positionals.size()));
    }

    args.character_id = positionals[0];
    args.build_name = positionals[1];

    size_t number_of_runs = 0;
    const std::string& runs_arg = positionals[2];
    auto [runs_ptr, runs_ec] = std::from_chars(runs_arg.c_str(), runs_arg.c_str() + runs_arg.size(), number_of_runs);
    if (runs_ec != std::errc{} || *runs_ptr != '\0')
    {
        return std::unexpected(std::format("Number of runs must be a positive integer, got: {}", runs_arg));
    }
    if (number_of_runs == 0)
    {
        return std::unexpected("Number of runs cannot be zero");
    }
    args.runs = number_of_runs;

    return args;
}

void print_help()
{
    constexpr std::string_view help_text = R"(Usage: resinless [OPTIONS] CHARACTER BUILD RUNS

Simulate Genshin Impact artifact farming. Run a domain RUNS times, equip
each drop that improves the build, and print the result.

Operands:
  CHARACTER        character ID, e.g. keqing
  BUILD            build name or tag, e.g. aggravate
                   Tags must uniquely identify a build. An unknown BUILD
                   lists the available builds for CHARACTER.
  RUNS             number of domain runs (1 or more)

Options:
  --weapon ID      use ID instead of the build's default weapon
  --seed N         seed the RNG (0-4294967295) for a repeatable run
                   Default: current Unix time.
  -h, --help       print this help and exit
  -V, --version    print version and exit

Examples:
  resinless keqing aggravate 100
  resinless keqing aggravate 1000 --seed 12345
  resinless keqing quickbloom 500 --weapon freedom_sworn)";

    std::println("{}", help_text);
}

} // namespace genshin
