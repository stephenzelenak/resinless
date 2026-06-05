#pragma once

#include <cstdint>

namespace genshin {

enum class Rarity : uint8_t
{
    one_star = 1,
    two_star = 2,
    three_star = 3,
    four_star = 4,
    five_star = 5
};

enum class Element : uint8_t
{
    none,
    pyro,
    hydro,
    cryo,
    electro,
    anemo,
    geo,
    dendro,
    physical
};

enum class WeaponType : uint8_t
{
    none,
    sword,
    polearm,
    catalyst,
    claymore,
    bow
};

} // namespace genshin
