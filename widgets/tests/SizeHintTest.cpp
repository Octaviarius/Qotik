#include <qotik/core/Application.h>
#include <qotik/widgets/Button.h>
#include <qotik/widgets/CommonStyle.h>
#include <qotik/widgets/GridLayout.h>

using namespace qotik;

struct Probe : Button
{
    using Button::Button;
    mutable int calls = 0;
    Size        sizeHint() const override
    {
        ++calls;
        return Button::sizeHint();
    }
};

int main()
{
    Application app;
    CommonStyle theme;
    Widget      root;
    root.setLayout<GridLayout>(1);
    Widget panel(&root);
    panel.setLayout<GridLayout>(2);
    Probe first(&panel), second(&panel);
    first.setText("A");
    second.setText("B");
    root.resize({480, 100});
    root.activateLayout();
    const auto before = root.preferredSize();
    const int  x      = second.geometry().x();
    root.resize({650, 120});
    root.activateLayout();
    if (first.calls != 1 || second.calls != 1 || second.geometry().x() == x)
    {
        return 1;
    }

    first.setText("A longer label");
    if (root.preferredSize().width() <= before.width() || first.calls != 2 || second.calls != 1)
    {
        return 2;
    }

    theme.metrics.minimumHeight = 90;
    root.setStyle(&theme);
    if (root.preferredSize().height() != 90 || first.calls != 3 || second.calls != 2)
    {
        return 3;
    }

    theme.metrics.minimumHeight = 105;
    root.setStyle(&theme);
    if (root.preferredSize().height() != 105)
    {
        return 4;
    }

    SizePolicy policy;
    policy.minimum = {360, 180};
    second.setSizePolicy(policy);
    if (root.preferredSize().height() != 180)
    {
        return 5;
    }

    second.setVisible(false);
    if (root.preferredSize().height() != 105)
    {
        return 6;
    }

    second.setVisible(true);
    if (root.preferredSize().height() != 180)
    {
        return 7;
    }

    second.setParent(nullptr);
    if (root.preferredSize().height() != 105)
    {
        return 8;
    }

    panel.setLayout<GridLayout>(1);
    first.updateGeometry();
    auto calls = first.calls;
    root.preferredSize();
    return first.calls != calls + 1;
}
