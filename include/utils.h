#pragma once

#include "genshin_types.h"
#include "artifact.h"

#include <string>
#include <utility>
#include <vector>

namespace genshin {

std::string format_aligned_keys(const std::vector<std::pair<std::string, std::string>>& entries);

WeaponType weapon_type_from_string(const std::string& s);
std::string weapon_type_to_string(const WeaponType w);

Element element_from_string(const std::string& s);
std::string element_to_string(const Element e);

StatType stat_type_from_string(const std::string& s);
std::string stat_type_to_string(StatType s);

std::string artifact_slot_to_string(ArtifactSlot slot);

std::string rarity_to_string(Rarity r);

} // namespace genshin
