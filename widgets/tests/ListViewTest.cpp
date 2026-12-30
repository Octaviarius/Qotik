#include <qotik/core/Application.h>
#include <qotik/widgets/ListView.h>
#include <qotik/widgets/StringModel.h>

using namespace qotik;
struct Probe : ListView
{
    using ListView::textInputEvent;
};

int main()
{
    Application app;
    Probe       v;
    auto        m     = std::make_shared<StringModel>();
    auto        group = m->appendRow({"Group"});
    auto        one   = m->appendRow({"Orange"}, group);
    auto        two   = m->appendRow({"Pear"}, group);
    v.setModel(m);
    v.resize({140, 80});
    if (!v.setRootIndex(group) || v.rowCount() != 2 || v.indexAt({1, 1}) != one)
    {
        return 1;
    }

    v.textInputEvent("Pe");
    if (v.currentIndex() != two || v.setCurrentIndex(group))
    {
        return 2;
    }

    v.textInputEvent("O");
    if (v.currentIndex() != one)
    {
        return 3;
    }

    m->clear();
    return !v.rootIndex().isValid() && v.rowCount() == 0 ? 0 : 4;
}
