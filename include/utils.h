#pragma once

#include "genshin_types.h"
#include "artifact.h"

#include <string>

namespace genshin {

WeaponType weapon_type_from_string(const std::string& s);
Element element_from_string(const std::string& s);
StatType stat_type_from_string(const std::string& s);

std::string stat_type_to_string(StatType stat);
std::string artifact_slot_to_string(ArtifactSlot slot);

} // namespace genshin

