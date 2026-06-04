#pragma once

#include "artifact.h"
#include "resin.h"

#include <array>
#include <cstdint>
#include <expected>
#include <optional>
#include <string>
#include <vector>

namespace genshin {

inline constexpr double ARTIFACT_DOMAIN_BONUS_DROP_CHANCE = 0.20;

struct Domain
{
    std::string name;
    std::string id;
    std::array<std::string, 2> drop_table;
    uint8_t resin_cost = 0;
};

auto load_domains() -> std::expected<std::vector<Domain>, std::string>;
auto run_domain(const Domain& domain, ResinPool& resin_pool) -> std::array<std::optional<Artifact>, 2>;

std::optional<Domain> find_domain_by_set_id(const std::vector<Domain>& domains, const std::string& set_id);

} // namespace genshin

