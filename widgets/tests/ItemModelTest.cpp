#include <qotik/core/Application.h>
#include <qotik/widgets/StringModel.h>
#include <stdexcept>

using namespace qotik;

namespace
{
class ReadOnly : public ItemModel
{
public:
    int rowCount(ModelIndex) const override
    {
        return 0;
    }

    int columnCount(ModelIndex) const override
    {
        return 1;
    }

    ModelIndex index(int, int, ModelIndex) const override
    {
        return {};
    }

    ModelIndex parent(ModelIndex) const override
    {
        return {};
    }

    std::string data(ModelIndex) const override
    {
        return {};
    }
};

bool checkStructure()
{
    ReadOnly   readOnly;
    ItemModel& fixed = readOnly;
    if (fixed.appendRow().isValid() || fixed.appendRows({{"x"}}).isValid() || fixed.insertRow(0).isValid()
        || fixed.removeRow(0) || fixed.setColumnCount(2) || fixed.clear())
    {
        return false;
    }

    StringModel storage;
    ItemModel&  model    = storage;
    int         appended = 0, resets = 0;
    model.rowsInserted.connect([&] { ++appended; });
    model.reset.connect([&] { ++resets; });
    if (!model.setColumnCount(2) || model.setColumnCount(0) || !model.setColumnCount(2) || resets != 1)
    {
        return false;
    }

    const auto a     = model.appendRow({"A"});
    const auto b     = model.insertRow(1, {"B", "2"});
    const auto child = model.appendRow({"b1"}, b);
    model.appendRow({"a1"}, a);
    model.appendRow({"leaf"}, child);
    const auto first  = model.insertRow(0, {"first"}, b);
    const auto root   = model.index(1);
    const auto second = model.index(1, 0, root);
    if (resets != 2 || appended != 5 || first != model.index(0, 0, root) || model.data(first) != "first"
        || model.parent(second) != root || model.parent(model.index(0, 0, second)) != second
        || model.setData(child, "expired") || model.setData(a, "expired") || model.rowCount(b))
    {
        return false;
    }

    if (model.removeRow(-1) || model.removeRow(2) || model.removeRow(0, model.index(1, 1)) || !model.removeRow(0)
        || resets != 3 || model.rowCount() != 1 || model.setData(first, "expired"))
    {
        return false;
    }

    const auto remaining = model.index(0);
    const auto branch    = model.index(1, 0, remaining);
    if (model.data(model.index(0, 1)) != "2" || model.parent(branch) != remaining
        || model.data(model.index(0, 0, branch)) != "leaf" || !model.removeRow(1, remaining))
    {
        return false;
    }

    if (!model.setColumnCount(1) || !model.setColumnCount(3) || model.columnCount() != 3
        || model.data(model.index(0)) != "B" || !model.data(model.index(0, 1)).empty()
        || model.data(model.index(0, 0, model.index(0))) != "first" || model.rowCount(model.index(0)) != 1)
    {
        return false;
    }

    const auto blank = model.appendRow();
    return model.setData(blank, "new") && model.clear() && !model.rowCount() && model.columnCount() == 3
        && appended == 6 && resets == 7;
}
} // namespace

bool checkBatch()
{
    StringModel model(2), other;
    const auto  parent    = model.appendRow({"parent"});
    const auto  old       = model.appendRow({"old"}, parent);
    int         calls     = 0;
    int         published = -1;
    model.rowsInserted.connect([&] {
        ++calls;
        published = model.rowCount(parent);
    });

    if (model.appendRows({}, parent).isValid() || calls)
    {
        return false;
    }

    try
    {
        model.appendRows(
            {
                {"good"},
                {"a", "b", "extra"}
        },
            parent);
        return false;
    }
    catch (const std::invalid_argument&)
    {
    }

    for (const auto invalid : {other.appendRow({"foreign"}), model.index(0, 1)})
    {
        try
        {
            model.appendRows({{"invalid parent"}}, invalid);
            return false;
        }
        catch (const std::invalid_argument&)
        {
        }
    }

    if (calls || model.rowCount(parent) != 1 || model.index(0, 0, parent) != old)
    {
        return false;
    }

    const auto first = model.appendRows(
        {
            {"a"},
            {"b", "c"},
            {}
    },
        parent);
    if (calls != 1 || published != 4 || first != model.index(1, 0, parent) || model.parent(first) != parent
        || model.data(old) != "old" || model.data(first) != "a" || !model.data(model.index(1, 1, parent)).empty()
        || model.data(model.index(2, 1, parent)) != "c" || !model.data(model.index(3, 0, parent)).empty())
    {
        return false;
    }

    model.clear();
    const auto next = model.appendRows({{"new"}, {"again"}});
    if (calls != 2 || model.rowCount() != 2 || next != model.index(0) || model.setData(old, "expired"))
    {
        return false;
    }

    try
    {
        model.appendRows({{"expired parent"}}, parent);
        return false;
    }
    catch (const std::invalid_argument&)
    {
    }

    return calls == 2;
}

int main()
{
    Application app;
    if (!checkStructure())
    {
        return 4;
    }

    if (!checkBatch())
    {
        return 3;
    }

    StringModel m(2), foreign;
    int         edits = 0, insertions = 0, resets = 0;
    m.dataChanged.connect([&](ModelIndex) { ++edits; });
    m.rowsInserted.connect([&]() { ++insertions; });
    m.reset.connect([&]() { ++resets; });
    auto a = m.appendRow({"A"});
    auto b = m.appendRow({"B", "C"}, a);
    auto c = m.index(0, 1, a);
    if (m.parent(b) != a || m.data(c) != "C" || m.rowCount(a) != 1 || m.index(2).isValid()
        || foreign.setData(c, "wrong"))
    {
        return 1;
    }

    m.setData(c, "D");
    m.setData(c, "D");
    m.clear();
    m.appendRow({"X"});
    return !m.setData(a, "old") && edits == 1 && insertions == 3 && resets == 1 ? 0 : 2;
}
