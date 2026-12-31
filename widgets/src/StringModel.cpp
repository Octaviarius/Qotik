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
    return append(&values, 1, p);
}

ModelIndex StringModel::appendRows(std::vector<std::vector<std::string>> rows, ModelIndex parent)
{
    return append(rows.data(), rows.size(), parent);
}

ModelIndex StringModel::append(std::vector<std::string>* rows, std::size_t count, ModelIndex p)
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
    const auto lastKey = base + (id - 1);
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
            nodes.push_back({p, std::move(rows[i]), {}, static_cast<int>(first + i)});
            nodes[slot].children.push_back(id + i);
        }
    }
    catch (...)
    {
        nodes[slot].children.resize(first);
        nodes.resize(id);
        throw;
    }

    const ModelIndex result(this, lastKey + 1, static_cast<int>(first), 0);
    rowsInserted();
    return result;
}

void StringModel::clear()
{
    // The root has no public key. Leave base at the last issued row key.
    base += nodes.size() - 1;
    nodes.clear();
    nodes.resize(1);
    reset();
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
    return valid(cell) ? nodes[cell.id - base].parent : ModelIndex();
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
