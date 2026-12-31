#include <qotik/core/Application.h>
#include <qotik/gui/Image.h>
#include <qotik/gui/Painter.h>
#include <qotik/widgets/CommonStyle.h>
#include <qotik/widgets/StyleRegistry.h>
#include <qotik/widgets/Switch.h>
#include <qotik/widgets/WidgetWindow.h>

using namespace qotik;

namespace
{
struct Host : WidgetWindow
{
    using WidgetWindow::keyPressEvent;
    using WidgetWindow::keyReleaseEvent;
    using WidgetWindow::mouseMoveEvent;
    using WidgetWindow::mousePressEvent;
    using WidgetWindow::mouseReleaseEvent;
};

struct Probe : Switch
{
    using Switch::paintEvent;
    using Switch::styleOption;
    using Switch::Switch;
};

bool checkActivation()
{
    Host      host;
    Switch    button(&host.root());
    const int empty = button.sizeHint().width();
    button.setText("Network");
    button.resize(button.sizeHint());
    if (button.isChecked() || button.size().width() <= empty || !button.isFocusable())
    {
        return false;
    }

    std::string log;
    button.pressed.connect([&] { log += 'P'; });
    button.released.connect([&] { log += 'R'; });
    button.toggled.connect([&](bool on) { log += on ? '1' : '0'; });
    button.clicked.connect([&] { log += 'C'; });
    const MouseEvent caption = {
        {button.size().width() - 2, 7},
        MouseButton::Left,
        0
    };

    const MouseEvent outside = {
        {-1, 7},
        MouseButton::Left,
        0
    };

    host.mousePressEvent(caption);
    host.mouseMoveEvent(outside);
    host.mouseReleaseEvent(outside);
    if (log != "PR" || button.isPressed() || button.isChecked())
    {
        return false;
    }

    log.clear();
    host.mousePressEvent(caption);
    host.mouseReleaseEvent(caption);
    if (log != "PR1C" || !button.states().testFlag(State::Checked))
    {
        return false;
    }

    log.clear();
    const KeyEvent space = {KeyEvent::Space, false, false, false, false};
    host.keyPressEvent(space);
    host.keyPressEvent({KeyEvent::Space, true, false, false, false});
    host.keyReleaseEvent(space);
    if (log != "PR0C" || button.isChecked())
    {
        return false;
    }

    log.clear();
    host.keyPressEvent(space);
    button.setEnabled(false);
    host.keyReleaseEvent(space);
    host.mousePressEvent(caption);
    host.mouseReleaseEvent(caption);
    button.click();
    button.checked = true;
    button.setChecked(true);
    button.toggle();
    return log == "PR10" && !button.isChecked() && !button.isPressed();
}

bool checkStyles()
{
    for (const auto& name : StyleRegistry::names())
    {
        auto  style = StyleRegistry::create(name);
        Probe button;
        button.setStyle(style.get());
        button.resize(button.sizeHint());
        const auto option = button.styleOption();
        const auto track  = style->partRect(Control::Switch, StylePart::Track, option);
        const auto left   = style->partRect(Control::Switch, StylePart::Handle, option);
        if (track.isEmpty() || left.isEmpty() || left.intersected(track) != left
            || button.hitTest(left.center()) != StylePart::Handle || button.hitTest({-1, 0}) != StylePart::None)
        {
            return false;
        }

        Image off(button.size()), on(button.size());
        {
            Painter painter(off);
            button.paintEvent(painter);
        }

        button.setChecked(true);
        const auto right = style->partRect(Control::Switch, StylePart::Handle, button.styleOption());
        if (right.left() <= left.left() || right.intersected(track) != right
            || button.hitTest(left.center()) != StylePart::Track || button.hitTest(right.center()) != StylePart::Handle)
        {
            return false;
        }

        {
            Painter painter(on);
            button.paintEvent(painter);
        }

        if (off.pixel(left.center()) == on.pixel(left.center())
            && off.pixel(right.center()) == on.pixel(right.center()))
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
    if (!checkActivation())
    {
        return 1;
    }

    return checkStyles() ? 0 : 2;
}
