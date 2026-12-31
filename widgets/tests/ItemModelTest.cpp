#include <qotik/core/Application.h>
#include <qotik/widgets/StringModel.h>
#include <stdexcept>

using namespace qotik;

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
