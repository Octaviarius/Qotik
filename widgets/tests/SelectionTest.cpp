#include <qotik/core/Application.h>
#include <qotik/widgets/ItemView.h>
#include <qotik/widgets/StringModel.h>

using namespace qotik;
struct Probe : ItemView
{
    using ItemView::keyPressEvent;
    using ItemView::mousePressEvent;
};

int main()
{
    Application app;
    auto        m     = std::make_shared<StringModel>();
    auto        first = m->appendRow({"A"});
    auto        last  = m->appendRow({"B"});
    StringModel other;
    Probe       v;
    v.resize({140, 36});
    v.setModel(m);
    int changes = 0;
    v.currentChanged.connect([&](ModelIndex) { ++changes; });
    v.mousePressEvent({
        {1, 1},
        MouseButton::Left,
        0,
        Widget::Body
    });

    if (v.currentIndex() != first || v.setCurrentIndex(other.appendRow({"C"})))
    {
        return 1;
    }

    v.keyPressEvent({KeyEvent::Down, false, false, false, false});
    if (v.currentIndex() != last || v.firstRow() != 1)
    {
        return 2;
    }

    v.setCurrentIndex(last);
    m->clear();
    return !v.currentIndex().isValid() && changes == 3 ? 0 : 3;
}
