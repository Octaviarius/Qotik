#include <algorithm>
#include <limits>
#include <qotik/widgets/StringModel.h>
#include <stdexcept>

namespace qotik
{
StringModel::StringModel(int columns)
    : columns(columns)
    , nodes(1)
{
    if (columns <= 0)
    {
        throw std::invalid_argument("Invalid column count");
    }
}

bool StringModel::valid(ModelIndex cell) const
{
    return cell.model == this && cell.isValid() && cell.column < columns && cell.id > base
        && cell.id - base < nodes.size() && nodes[cell.id - base].row == cell.row;
}

int StringModel::columnCount(ModelIndex p) const
{
    return p == ModelIndex() || (valid(p) && p.column == 0) ? columns : 0;
}

int StringModel::rowCount(ModelIndex p) const
{
    return columnCount(p) ? static_cast<int>(nodes[p.model ? p.id - base : 0].children.size()) : 0;
}

ModelIndex StringModel::appendRow(std::vector<std::string> values, ModelIndex p)
{
    return insert(&values, 1, p);
}

ModelIndex StringModel::appendRows(std::vector<std::vector<std::string>> rows, ModelIndex parent)
{
    return insert(rows.data(), rows.size(), parent);
}

ModelIndex StringModel::insertRow(int row, std::vector<std::string> values, ModelIndex p)
{
    if (!columnCount(p) || row < 0 || row > rowCount(p))
    {
        return {};
    }

    return insert(&values, 1, p, row);
}

std::size_t StringModel::nextBase() const
{
    // Retire every key issued before a reset, including removed descendants.
    const auto next = base + (nodes.size() - 1);
    if (nodes.size() - 1 > (std::numeric_limits<std::size_t>::max)() - next)
    {
        throw std::length_error("Model key space exhausted");
    }

    return next;
}

ModelIndex StringModel::insert(std::vector<std::string>* rows, std::size_t count, ModelIndex p, int before)
{
    if (!columnCount(p))
    {
        throw std::invalid_argument("Invalid row parent");
    }

    if (!count)
    {
        return {};
    }

    const auto slot    = p.model ? p.id - base : 0;
    const auto first   = nodes[slot].children.size();
    const auto id      = nodes.size();
    const bool shift   = before >= 0 && static_cast<std::size_t>(before) < first;
    const auto origin  = shift ? nextBase() : base;
    const auto lastKey = origin + (id - 1);
    if (count > static_cast<std::size_t>((std::numeric_limits<int>::max)()) - first
        || count > (std::numeric_limits<std::size_t>::max)() - lastKey)
    {
        throw std::length_error("Too many rows");
    }

    for (std::size_t i = 0; i < count; ++i)
    {
        if (rows[i].size() > static_cast<std::size_t>(columns))
        {
            throw std::invalid_argument("Invalid row");
        }

        rows[i].resize(columns);
    }

    // Keep vector growth amortized for the single-row API. Node insertion
    // can relocate the parent, so reacquire it by slot after every push.
    try
    {
        for (std::size_t i = 0; i < count; ++i)
        {
            nodes.push_back({slot, std::move(rows[i]), {}, static_cast<int>(first + i)});
            nodes[slot].children.push_back(id + i);
        }
    }
    catch (...)
    {
        nodes[slot].children.resize(first);
        nodes.resize(id);
        throw;
    }

    if (shift)
    {
        auto& siblings = nodes[slot].children;
        std::rotate(siblings.begin() + before, siblings.begin() + first, siblings.end());
        for (std::size_t i = before; i < siblings.size(); ++i)
        {
            nodes[siblings[i]].row = static_cast<int>(i);
        }

        base = origin;
        const ModelIndex result(this, lastKey + 1, before, 0);
        reset();
        return result;
    }

    const ModelIndex result(this, lastKey + 1, static_cast<int>(first), 0);
    rowsInserted();
    return result;
}

bool StringModel::removeRow(int row, ModelIndex p)
{
    if (row < 0 || row >= rowCount(p))
    {
        return false;
    }

    const auto               origin = nextBase();
    std::vector<std::size_t> remap(nodes.size());
    auto&                    siblings = nodes[p.model ? p.id - base : 0].children;
    const auto               removed  = siblings[row];
    siblings.erase(siblings.begin() + row);
    for (std::size_t i = row; i < siblings.size(); ++i)
    {
        nodes[siblings[i]].row = static_cast<int>(i);
    }

    // Parents always precede children in storage, even after sibling insertion.
    // Compact in one pass without recursing through arbitrarily deep subtrees.
    std::size_t write = removed;
    for (std::size_t i = removed + 1; i < nodes.size(); ++i)
    {
        const auto parent = nodes[i].parent;
        if (parent >= removed && !remap[parent])
        {
            continue;
        }

        remap[i]       = write;
        nodes[write++] = std::move(nodes[i]);
    }

    nodes.resize(write);
    for (auto& node : nodes)
    {
        if (node.parent >= removed)
        {
            node.parent = remap[node.parent];
        }

        for (auto& child : node.children)
        {
            if (child >= removed)
            {
                child = remap[child];
            }
        }
    }

    base = origin;
    reset();
    return true;
}

bool StringModel::setColumnCount(int count)
{
    if (count <= 0 || count == columns)
    {
        return count == columns;
    }

    const auto  origin = nextBase();
    std::size_t i      = 1;
    try
    {
        for (; i < nodes.size(); ++i)
        {
            nodes[i].cells.resize(count);
        }
    }
    catch (...)
    {
        // Only growth allocates. Shrink completed rows to their original width.
        while (i > 1)
        {
            nodes[--i].cells.resize(columns);
        }

        throw;
    }

    columns = count;
    base    = origin;
    reset();
    return true;
}

bool StringModel::clear()
{
    // The root has no public key. Leave base at the last issued row key.
    base += nodes.size() - 1;
    nodes.clear();
    nodes.resize(1);
    reset();
    return true;
}

ModelIndex StringModel::index(int row, int column, ModelIndex p) const
{
    if (row < 0 || column < 0 || column >= columns || row >= rowCount(p))
    {
        return {};
    }

    return {this, base + nodes[p.model ? p.id - base : 0].children[row], row, column};
}

ModelIndex StringModel::parent(ModelIndex cell) const
{
    const auto slot = valid(cell) ? nodes[cell.id - base].parent : 0;
    return slot ? ModelIndex(this, base + slot, nodes[slot].row, 0) : ModelIndex();
}

std::string StringModel::data(ModelIndex cell) const
{
    return valid(cell) ? nodes[cell.id - base].cells[cell.column] : std::string();
}

bool StringModel::setData(ModelIndex cell, const std::string& text)
{
    if (!valid(cell))
    {
        return false;
    }

    auto& value = nodes[cell.id - base].cells[cell.column];
    if (value != text)
    {
        value = text;
        dataChanged(cell);
    }

    return true;
}

StringModel::~StringModel() = default;
} // namespace qotik
