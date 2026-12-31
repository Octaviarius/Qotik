#include <qotik/core/Application.h>
#include <qotik/gui/Image.h>
#include <qotik/gui/Painter.h>
#include <qotik/widgets/ItemView.h>
#include <qotik/widgets/StringModel.h>
#include <qotik/widgets/StyleRegistry.h>
#include <qotik/widgets/WidgetWindow.h>

using namespace qotik;

struct Host : WidgetWindow
{
    using WidgetWindow::keyPressEvent;
    using WidgetWindow::textInputEvent;
};

struct Custom : ItemDelegate
{
    mutable std::string last;
    void                paint(Painter&, const Style&, const StyleContext&, ModelIndex index) const override
    {
        last = index.model->data(index);
    }
};

int main()
{
    Application app;
    Host        w;
    ItemView    v(&w.root()), other(&w.root());
    v.resize({160, 72});
    other.setGeometry({170, 0, 160, 72});
    auto model = std::make_shared<StringModel>();
    auto a     = model->appendRow({"A"});
    v.setModel(model);
    other.setModel(model);
    auto policy = std::make_shared<Custom>();
    other.setDelegate(policy);
    w.show();
    app.eventLoop().processEvents();
    if (!v.edit(a) || !v.editor())
    {
        return 1;
    }

    w.textInputEvent("B");
    w.keyPressEvent({KeyEvent::Enter, false, false, false, false});
    app.eventLoop().processEvents();
    if (model->data(a) != "B" || v.editor() || policy->last != "B")
    {
        return 2;
    }

    v.edit(a);
    w.textInputEvent("C");
    w.keyPressEvent({KeyEvent::Escape, false, false, false, false});

    if (model->data(a) != "B" || v.editor())
    {
        return 3;
    }

    for (auto name : {"fusion", "windows-classic"})
    {
        auto style                 = StyleRegistry::create(name);
        style->palette.onSelection = Color::Red;
        style->palette.selection   = Color::Black;
        style->font                = Font("Segoe UI", 24);
        Image target(Size(80, 40));
        {
            Painter      p(target);
            ItemDelegate delegate;
            StyleContext context;
            context.rect   = {0, 0, 80, 40};
            context.states = States(State::Selected) | State::Enabled;
            delegate.paint(p, *style, context, a);
        }

        bool ink = false;
        for (int y = 0; y < 40; ++y)
        {
            for (int x = 0; x < 80; ++x)
            {
                if (target.pixel({x, y}).red() > 160)
                {
                    ink = true;
                }
            }
        }

        if (!ink)
        {
            return 4;
        }
    }

    return 0;
}
