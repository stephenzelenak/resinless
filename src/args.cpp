#include "args.h"

#include <charconv>
#include <cstdint>
#include <cstring>
#include <expected>
#include <format>
#include <optional>
#include <string_view>
#include <vector>

namespace genshin {

auto parse_args(int argc, char* argv[]) -> std::expected<Args, std::string>
{
    Args args;
    std::vector<std::string> positionals = {};

    // optional arguments
    bool skip_next = false;
    for (int i = 1; i < argc; ++i)
    {
        if (skip_next)
        {
            skip_next = false;
            continue;
        }
        std::string_view arg = argv[i];
        if (arg == "--weapon")
        {
            skip_next = true;
            if (i + 1 >= argc)
            {
                return std::unexpected("--weapon requires a value");
            }
            args.weapon_override = argv[i + 1];
        }
        else if (arg == "--seed")
        {
            skip_next = true;
            if (i + 1 >= argc)
            {
                return std::unexpected("--seed requires a value");
            }
            const char* seed_arg = argv[i + 1];
            uint64_t seed = 0;
            auto [seed_ptr, seed_ec] = std::from_chars(seed_arg, seed_arg + std::strlen(seed_arg), seed);
            if (seed_ec != std::errc{} || *seed_ptr != '\0')
            {
                return std::unexpected("Seed must be a positive integer, got: " + std::string(seed_arg));
            }
            args.seed = seed;
        }
        else if (arg.starts_with("-"))
        {
            return std::unexpected(std::format("Unknown argument: {}", arg));
        }
        else
        {
            positionals.push_back(std::string(arg));
        }
    }
    if (positionals.size() != 3)
    {
        return std::unexpected(std::format("Usage: {} [character_id] [build] [number of runs]", argv[0]));
    }

    args.character_id = positionals[0];
    args.build_name = positionals[1];

    size_t number_of_runs = 0;
    const std::string& runs_arg = positionals[2];
    auto [runs_ptr, runs_ec] = std::from_chars(runs_arg.c_str(), runs_arg.c_str() + runs_arg.size(), number_of_runs);
    if (runs_ec != std::errc{} || *runs_ptr != '\0')
    {
        return std::unexpected("Number of runs must be a positive integer, got: " + runs_arg);
    }
    if (number_of_runs == 0)
    {
        return std::unexpected("Number of runs cannot be zero");
    }
    args.runs = number_of_runs;

    return args;
}

} // namespace genshin

