#include <qotik/core/Application.h>
#include <qotik/core/SignalBlocker.h>
#include <qotik/gui/Painter.h>
#include <qotik/widgets/CheckBox.h>
#include <qotik/widgets/RadioButton.h>
#include <qotik/widgets/StyleRegistry.h>
#include <qotik/widgets/WidgetWindow.h>

using namespace qotik;

namespace
{
struct Host : WidgetWindow
{
    using WidgetWindow::keyPressEvent;
    using WidgetWindow::keyReleaseEvent;
    using WidgetWindow::mousePressEvent;
    using WidgetWindow::mouseReleaseEvent;
};

bool checkTransitions()
{
    CheckBox box;
    if (box.isTristate() || box.checkState() != CheckState::Unchecked)
    {
        return false;
    }

    // Record exact states, Boolean edges (+/-) and completed activations (.).
    std::string events;
    bool        consistent = true;
    box.checkStateChanged.connect([&](CheckState state) {
        consistent  = consistent && box.checkState() == state && box.isChecked() == (state != CheckState::Unchecked)
                   && box.states().testFlag(State::PartiallyChecked) == (state == CheckState::PartiallyChecked)
                   && box.states().testFlag(State::Checked) == box.isChecked();
        events     += state == CheckState::Unchecked ? 'U' : state == CheckState::Checked ? 'C' : 'P';
    });

    box.toggled.connect([&](bool on) { events += on ? '+' : '-'; });
    box.clicked.connect([&] { events += '.'; });
    box.setCheckState(CheckState::PartiallyChecked);
    box.setCheckState(CheckState::PartiallyChecked);
    if (!box.isTristate() || events != "P+")
    {
        return false;
    }

    box.setChecked(true);
    box.checked = false;
    box.checked = true;
    box.setCheckState(CheckState::PartiallyChecked);
    box.setTristate(false);
    if (box.isTristate() || box.checkState() != CheckState::Checked || events != "P+CU-C+PC")
    {
        return false;
    }

    events.clear();
    box.setTristate();
    box.click();
    box.click();
    box.click();
    if (events != "U-.P+.C.")
    {
        return false;
    }

    events.clear();
    box.setEnabled(false);
    box.click();
    box.toggle();
    box.toggle();
    box.checked = false;
    if (events != "U-P+U-")
    {
        return false;
    }

    SignalBlocker block(box.toggled);
    box.setCheckState(CheckState::PartiallyChecked);
    box.setChecked(false);
    return consistent && events == "U-P+U-PU";
}

bool checkInput()
{
    Host     host;
    CheckBox box(&host.root());
    box.setTristate();
    box.resize({100, 28});
    const MouseEvent in = {
        {8, 10},
        MouseButton::Left,
        0
    };

    const MouseEvent out = {
        {110, 10},
        MouseButton::Left,
        0
    };

    const KeyEvent space = {KeyEvent::Space, false, false, false, false};
    host.mousePressEvent(in);
    host.mouseReleaseEvent(out);
    if (box.checkState() != CheckState::Unchecked)
    {
        return false;
    }

    host.mousePressEvent(in);
    host.mouseReleaseEvent(in);
    if (box.checkState() != CheckState::PartiallyChecked)
    {
        return false;
    }

    host.keyPressEvent(space);
    host.keyPressEvent({KeyEvent::Space, true, false, false, false});
    host.keyReleaseEvent(space);
    if (box.checkState() != CheckState::Checked)
    {
        return false;
    }

    RadioGroup  group;
    RadioButton a(group, &host.root()), b(group, &host.root());
    a.setChecked(true);
    b.setTristate();
    b.setCheckState(CheckState::PartiallyChecked);
    if (b.isTristate() || b.isChecked() || group.checkedButton() != &a)
    {
        return false;
    }

    b.setFocus();
    for (int i = 0; i < 2; ++i)
    {
        host.keyPressEvent(space);
        host.keyReleaseEvent(space);
    }

    return group.checkedButton() == &b && !a.isChecked() && b.checkState() == CheckState::Checked;
}

bool checkIndicators(bool enabled)
{
    struct PaintBox : CheckBox
    {
        using CheckBox::paintEvent;
    };

    for (const auto& name : StyleRegistry::names())
    {
        auto     style = StyleRegistry::create(name);
        PaintBox box;
        box.setStyle(style.get());
        box.setEnabled(enabled);
        box.resize({32, 32});
        Image empty(box.size()), partial(box.size()), full(box.size());
        for (auto* frame : {&empty, &partial, &full})
        {
            box.setCheckState(frame == &empty   ? CheckState::Unchecked :
                              frame == &partial ? CheckState::PartiallyChecked :
                                                  CheckState::Checked);
            Painter p(*frame);
            p.clear(style->palette.window);
            box.paintEvent(p);
        }

        bool differsFromEmpty = false, differsFromFull = false;
        for (int y = 0; y < 32; ++y)
        {
            for (int x = 0; x < 32; ++x)
            {
                const Point point(x, y);
                const auto  pixel = partial.pixel(point);
                differsFromEmpty  = differsFromEmpty || pixel != empty.pixel(point);
                differsFromFull   = differsFromFull || pixel != full.pixel(point);
            }
        }

        if (!differsFromEmpty || !differsFromFull)
        {
            return false;
        }
    }

    return true;
}
} // namespace

int main()
{
    Application app;
    if (!checkTransitions())
    {
        return 4;
    }

    if (!checkInput())
    {
        return 5;
    }

    if (!checkIndicators(true) || !checkIndicators(false))
    {
        return 6;
    }

    WidgetWindow window;
    CheckBox     box(&window.root());
    box.setText("Toggle");
    box.resize(box.sizeHint());
    int  changes = 0, clicks = 0;
    bool current = false;
    box.toggled.connect([&](bool on) {
        ++changes;
        current = on;
    });

    box.clicked.connect([&] { ++clicks; });
    box.setChecked(true);
    box.checked = true;
    if (!current || changes != 1 || !box.states().testFlag(State::Checked) || clicks)
    {
        return 1;
    }

    window.show();
    app.eventLoop().processEvents();
    box.click();
    if (current || box.isChecked() || changes != 2 || clicks != 1)
    {
        return 2;
    }

    box.setEnabled(false);
    box.click();
    box.toggle();
    return changes == 3 && current && clicks == 1 ? 0 : 3;
}
