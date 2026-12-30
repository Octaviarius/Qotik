#pragma once

#include <map>
#include <qotik/widgets/StyleRegistry.h>

namespace qotik
{
namespace detail
{
    using StyleFactories = std::map<std::string, StyleRegistry::Factory>;

    StyleFactories  builtInStyles();
    StyleFactories* styleFactories() noexcept;
} // namespace detail
} // namespace qotik
