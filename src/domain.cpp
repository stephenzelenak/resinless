#include "domain.h"

#include "artifact.h"
#include "artifact_set.h"
#include "constants.h"
#include "json_loader.h"
#include "rng.h"

#include <cstdint>
#include <expected>
#include <filesystem>
#include <vector>

namespace genshin {

auto load_domains(const std::vector<ArtifactSet>& sets) -> std::expected<std::vector<Domain>, std::string>
{
    const std::filesystem::path domain_json_path = data_dir() / "domains.json";

    std::expected<nlohmann::json, std::string> domains_json = load_json(domain_json_path);
    if (!domains_json)
    {
        return std::unexpected(domains_json.error());
    }

    std::vector<Domain> domains;
    for (const auto& domain : domains_json.value()["domains"])
    {
        std::string drops1 = domain["drops"][0];
        std::string drops2 = domain["drops"][1];
        std::expected<uint16_t, std::string> drops_index1 = find_set_index(sets, drops1);

        if (!drops_index1)
        {
            return std::unexpected(drops_index1.error());
        }

        std::expected<uint16_t, std::string> drops_index2 = find_set_index(sets, drops2);
        if (!drops_index2)
        {
            return std::unexpected(drops_index2.error());
        }

        Domain new_domain = {.name = domain["name"],
                             .id = domain["id"],
                             .drop_table = {*drops_index1, *drops_index2},
                             .resin_cost = domain["resin_cost"]};
        domains.push_back(std::move(new_domain));
    }

    return domains;
}

auto run_domain(const Domain& domain, ResinPool& resin_pool) -> std::array<std::optional<Artifact>, 2>
{
    resin_pool.total_spent += domain.resin_cost;

    std::array<std::optional<Artifact>, 2> artifact_drops;

    Artifact artifact1 = generate_artifact(Rarity::five_star);
    artifact1.set_index = roll_chance(0.5) ? domain.drop_table[0] : domain.drop_table[1];
    artifact_drops[0] = std::move(artifact1);

    if (roll_chance(ARTIFACT_DOMAIN_BONUS_DROP_CHANCE))
    {
        Artifact artifact2 = generate_artifact(Rarity::five_star);
        artifact2.set_index = roll_chance(0.5) ? domain.drop_table[0] : domain.drop_table[1];
        artifact_drops[1] = std::move(artifact2);
    }

    return artifact_drops;
}

std::optional<Domain> find_domain_by_set_id(const std::vector<Domain>& domains, uint16_t set_id)
{
    for (const auto& domain : domains)
    {
        if (set_id == domain.drop_table[0] || set_id == domain.drop_table[1])
        {
            return domain;
        }
    }

    return std::nullopt;
}

} // namespace genshin

