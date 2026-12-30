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
    if (!columnCount(p) || values.size() > static_cast<std::size_t>(columns))
    {
        throw std::invalid_argument("Invalid row");
    }

    values.resize(columns);
    const auto slot = p.model ? p.id - base : 0;
    const auto id   = nodes.size();
    const int  row  = rowCount(p);
    nodes.push_back({p, std::move(values), {}, row});
    try
    {
        nodes[slot].children.push_back(id);
    }
    catch (...)
    {
        nodes.pop_back();
        throw;
    }

    const ModelIndex result(this, id + base, row, 0);
    rowsInserted();
    return result;
}

void StringModel::clear()
{
    base += nodes.size();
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
