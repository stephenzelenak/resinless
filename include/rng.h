#pragma once

#include <cstdint>
#include <random>

std::mt19937& get_rng();
void seed_rng(uint32_t seed);

int roll_int(int min, int max);
bool roll_chance(double probability);

