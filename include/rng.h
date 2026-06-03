#pragma once

#include <random>

std::mt19937& get_rng();
int roll_int(int min, int max);
bool roll_chance(double probability);

