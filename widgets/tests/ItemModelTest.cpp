#include <qotik/core/Application.h>
#include <qotik/widgets/StringModel.h>

using namespace qotik;

int main()
{
    Application app;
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
