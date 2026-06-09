#include "utils.h"

#include "genshin_types.h"
#include "szlib.h"

namespace genshin {

WeaponType weapon_type_from_string(const std::string& s)
{
    if (s == "sword")
        return WeaponType::sword;
    if (s == "polearm")
        return WeaponType::polearm;
    if (s == "catalyst")
        return WeaponType::catalyst;
    if (s == "claymore")
        return WeaponType::claymore;
    if (s == "bow")
        return WeaponType::bow;

    SZ_ASSERT(false);
    return WeaponType::none;
}

Element element_from_string(const std::string& s)
{
    if (s == "pyro")
        return Element::pyro;
    if (s == "hydro")
        return Element::hydro;
    if (s == "cryo")
        return Element::cryo;
    if (s == "electro")
        return Element::electro;
    if (s == "anemo")
        return Element::anemo;
    if (s == "geo")
        return Element::geo;
    if (s == "dendro")
        return Element::dendro;

    SZ_ASSERT(false);
    return Element::none;
}

StatType stat_type_from_string(const std::string& s)
{
    if (s == "hp")
        return StatType::hp;
    if (s == "atk")
        return StatType::atk;
    if (s == "def")
        return StatType::def;
    if (s == "atk_percent")
        return StatType::atk_percent;
    if (s == "hp_percent")
        return StatType::hp_percent;
    if (s == "def_percent")
        return StatType::def_percent;
    if (s == "energy_recharge")
        return StatType::energy_recharge;
    if (s == "elemental_mastery")
        return StatType::elemental_mastery;
    if (s == "crit_rate")
        return StatType::crit_rate;
    if (s == "crit_dmg")
        return StatType::crit_dmg;
    if (s == "healing_bonus")
        return StatType::healing_bonus;
    if (s == "pyro_dmg")
        return StatType::pyro_dmg;
    if (s == "hydro_dmg")
        return StatType::hydro_dmg;
    if (s == "cryo_dmg")
        return StatType::cryo_dmg;
    if (s == "electro_dmg")
        return StatType::electro_dmg;
    if (s == "anemo_dmg")
        return StatType::anemo_dmg;
    if (s == "geo_dmg")
        return StatType::geo_dmg;
    if (s == "dendro_dmg")
        return StatType::dendro_dmg;
    if (s == "physical_dmg")
        return StatType::physical_dmg;

    SZ_ASSERT(false);
    return StatType::none;
}

std::string stat_type_to_string(StatType stat)
{
    switch (stat)
    {
    case StatType::hp:
        return "HP";
    case StatType::atk:
        return "ATK";
    case StatType::def:
        return "DEF";
    case StatType::hp_percent:
        return "HP%";
    case StatType::atk_percent:
        return "ATK%";
    case StatType::def_percent:
        return "DEF%";
    case StatType::elemental_mastery:
        return "EM";
    case StatType::energy_recharge:
        return "Energy Recharge%";
    case StatType::crit_rate:
        return "CRIT Rate%";
    case StatType::crit_dmg:
        return "CRIT DMG%";
    case StatType::healing_bonus:
        return "Healing Bonus%";
    case StatType::pyro_dmg:
        return "Pyro DMG%";
    case StatType::hydro_dmg:
        return "Hydro DMG%";
    case StatType::cryo_dmg:
        return "Cryo DMG%";
    case StatType::electro_dmg:
        return "Electro DMG%";
    case StatType::anemo_dmg:
        return "Anemo DMG%";
    case StatType::geo_dmg:
        return "Geo DMG%";
    case StatType::dendro_dmg:
        return "Dendro DMG%";
    case StatType::physical_dmg:
        return "Physical DMG%";
    default:
        return "Unknown";
    }
}

std::string artifact_slot_to_string(ArtifactSlot slot)
{
    switch (slot)
    {
    case ArtifactSlot::flower:
        return "Flower";
    case ArtifactSlot::feather:
        return "Feather";
    case ArtifactSlot::sands:
        return "Sands";
    case ArtifactSlot::goblet:
        return "Goblet";
    case ArtifactSlot::circlet:
        return "Circlet";
    default:
        SZ_ASSERT(false);
    }
}

} // namespace genshin

