#include <qotik/core/Application.h>
#include <qotik/widgets/WidgetWindow.h>

using namespace qotik;

struct Fill : Layout
{
    using Layout::Layout;
    Size measure(const std::vector<Widget*>& items) const override
    {
        return items.empty() ? Size() : Size(20, 10);
    }

    void arrange(const std::vector<Widget*>& items, Rect area) const override
    {
        for (auto* child : items)
        {
            place(*child, area);
        }
    }
};

int main()
{
    Application  app;
    WidgetWindow w;
    Widget       child(&w.root());
    w.root().setLayout<Fill>(Margins(1, 2, 3, 4));
    w.resize(300, 200);
    if (child.geometry() != Rect(1, 2, 296, 194) || w.root().preferredSize() != Size(24, 16))
    {
        return 1;
    }

    child.setVisible(false);
    return w.root().sizeHint() == Size(4, 6) ? 0 : 2;
}
