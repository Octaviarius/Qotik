#include "StyleFactories.h"

namespace qotik
{
bool StyleRegistry::add(const std::string& name, Factory factory)
{
    auto* factories = detail::styleFactories();
    return factories && factory && !name.empty() && factories->emplace(name, factory).second;
}

std::unique_ptr<Style> StyleRegistry::create(const std::string& name)
{
    const auto* factories = detail::styleFactories();
    if (!factories)
    {
        return nullptr;
    }

    const auto it = factories->find(name);
    return it != factories->end() ? it->second() : nullptr;
}

std::vector<std::string> StyleRegistry::names()
{
    std::vector<std::string> keys;
    if (const auto* factories = detail::styleFactories())
    {
        keys.reserve(factories->size());
        for (const auto& entry : *factories)
        {
            keys.push_back(entry.first);
        }
    }

    return keys;
}
} // namespace qotik
