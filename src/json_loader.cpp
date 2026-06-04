#include "json_loader.h"

#include <fstream>

namespace genshin {

auto load_json(const std::filesystem::path& path) -> std::expected<nlohmann::json, std::string>
{
    std::ifstream f(path);
    if (!f.is_open())
    {
        return std::unexpected("Could not open file: " + path.filename().string());
    }
    try
    {
        return nlohmann::json::parse(f);
    }
    catch (const nlohmann::json::parse_error& e)
    {
        return std::unexpected(std::string("JSON parse error: ") + e.what());
    }
}
} // namespace genshin

