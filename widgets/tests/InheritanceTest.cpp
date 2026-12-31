#include <qotik/core/Application.h>
#include <qotik/widgets/CommonStyle.h>
#include <qotik/widgets/StyleRegistry.h>
#include <qotik/widgets/Widget.h>

using namespace qotik;

struct Probe : Widget
{
    using Widget::Widget;
    int  styles = 0, palettes = 0;
    void styleChangeEvent() override
    {
        ++styles;
    }

    void paletteChangeEvent() override
    {
        ++palettes;
    }
};

int main()
{
    Application app;
    Palette     global, local;
    CommonStyle fallback;
    auto        custom = StyleRegistry::create("Material 3");
    Probe       root, other, group(&root), child(&group);
    Widget::setDefaultPalette(&global);
    if (&child.palette() != &global || child.palettes != 1 || other.palettes != 1)
    {
        return 1;
    }

    group.setPalette(&local);
    child.setStyle(custom.get());
    Widget::setDefaultStyle(&fallback);
    if (child.styles != 1 || &child.palette() != &local || &child.style() != custom.get())
    {
        return 2;
    }

    Widget::setDefaultPalette(nullptr);
    if (child.palettes != 2 || &root.palette() != &fallback.defaultPalette())
    {
        return 3;
    }

    child.setParent(&other);
    if (&child.palette() != &custom->defaultPalette() || child.palettes != 3)
    {
        return 4;
    }

    child.resetStyle();
    if (child.styles != 2 || child.palettes != 4 || &child.palette() != &fallback.defaultPalette())
    {
        return 5;
    }

    group.resetPalette();
    if (&group.palette() != &root.palette())
    {
        return 6;
    }

    Widget::setDefaultStyle(nullptr);
}
