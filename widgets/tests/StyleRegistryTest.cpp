#include <qotik/core/Application.h>
#include <qotik/widgets/CommonStyle.h>
#include <qotik/widgets/StyleRegistry.h>
#include <qotik/widgets/Widget.h>

using namespace qotik;

namespace
{
struct HalfStyle : CommonStyle
{
    mutable PainterPath path;
    Shape               shape(Primitive element, Rect bounds) const override
    {
        bounds.setWidth(bounds.width() / 2);
        path = Style::shape(element, bounds).outline(RectF(bounds));
        return Shape::path(path);
    }
};
} // namespace

int main()
{
    const std::vector<std::string> keys = {"aqua",
                                           "breeze",
                                           "brutalism",
                                           "flat",
                                           "fusion",
                                           "glassmorphism",
                                           "gtk",
                                           "holo-dark",
                                           "material-3",
                                           "neumorphism",
                                           "rounded",
                                           "slanted",
                                           "square",
                                           "windows-classic",
                                           "windows-modern",
                                           "xp-luna"};
    for (int i = 0; i < 2; ++i)
    {
        if (!StyleRegistry::names().empty() || StyleRegistry::create("flat")
            || StyleRegistry::add<CommonStyle>("custom"))
        {
            return 1;
        }

        Application app;
        if (StyleRegistry::names() != keys || StyleRegistry::create("unknown") || StyleRegistry::add<CommonStyle>("")
            || StyleRegistry::add("empty", nullptr) || StyleRegistry::add<CommonStyle>("fusion")
            || !StyleRegistry::add<HalfStyle>("custom") || StyleRegistry::add<CommonStyle>("custom"))
        {
            return 2;
        }

        auto custom = StyleRegistry::create("custom");
        auto square = StyleRegistry::create("square");
        if (!custom || !square)
        {
            return 3;
        }

        Widget parent;
        Widget child(&parent);
        Widget::setDefaultStyle(custom.get());
        const Rect r(0, 0, 100, 40);
        if (!child.style().contains(Primitive::Button, r, {25, 20})
            || child.style().contains(Primitive::Button, r, {75, 20}))
        {
            return 4;
        }

        parent.setStyle(square.get());
        if (!child.style().contains(Primitive::Button, r, {0, 0}))
        {
            return 5;
        }

        parent.setStyle(nullptr);
        Widget::setDefaultStyle(nullptr);
        for (const auto& key : keys)
        {
            auto a = StyleRegistry::create(key);
            auto b = StyleRegistry::create(key);
            if (!a || !b || a->palette.accent.normal != b->palette.accent.normal
                || !a->contains(Primitive::Button, r, r.center()) || !a->outline(Primitive::Button, {}).isEmpty())
            {
                return 6;
            }

            const auto initial       = b->palette.accent.normal;
            a->palette.accent.normal = Color::Red;
            if (b->palette.accent.normal != initial)
            {
                return 7;
            }
        }
    }

    return 0;
}
