#pragma once

#include <cstdint>
#include <random>

namespace genshin {

inline std::mt19937 rng_engine(std::random_device{}());

inline std::mt19937& get_rng()
{
    return rng_engine;
}

inline void seed_rng(uint32_t seed)
{
    get_rng().seed(seed);
}

inline int roll_int(int min, int max)
{
    std::uniform_int_distribution<int> dist(min, max);
    return dist(get_rng());
}

inline bool roll_chance(double probability)
{
    std::bernoulli_distribution dist(probability);
    return dist(get_rng());
}

} // namespace genshin

