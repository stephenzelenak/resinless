#include "rng.h"
#include <random>

std::mt19937& get_rng()
{
    static std::mt19937 rng(std::random_device{}());
    return rng;
}

int roll_int(int min, int max)
{
    std::uniform_int_distribution<int> dist(min, max);
    return dist(get_rng());
}

bool roll_chance(double probability)
{
    std::bernoulli_distribution dist(probability);
    return dist(get_rng());
}

