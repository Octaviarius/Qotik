#include <cmath>
#include <limits>
#include <qotik/core/Application.h>
#include <qotik/gui/Image.h>
#include <qotik/gui/Painter.h>
#include <qotik/widgets/SpinBox.h>
#include <qotik/widgets/WidgetWindow.h>
#include <stdexcept>
#include <vector>

using namespace qotik;

namespace
{
struct Host : WidgetWindow
{
    using WidgetWindow::inputMethodRect;
    using WidgetWindow::keyPressEvent;
    using WidgetWindow::mousePressEvent;
    using WidgetWindow::mouseReleaseEvent;
    using WidgetWindow::textInputEvent;

    void key(unsigned code)
    {
        keyPressEvent({code, false, false, false, false});
    }
};

template <class F>
bool rejects(F change)
{
    try
    {
        change();
    }
    catch (const std::invalid_argument&)
    {
        return true;
    }

    return false;
}

template <class T>
bool checkLimits()
{
    const T    low  = std::numeric_limits<T>::lowest();
    const T    high = (std::numeric_limits<T>::max)();
    SpinBox<T> box;
    box.setRange(low, high);
    box.setSingleStep(high);
    box.setValue(high);
    box.stepUp();
    if (box.value() != high)
    {
        return false;
    }

    const auto maximum = box.text();
    box.setValue(low);
    box.stepDown();
    if (box.value() != low)
    {
        return false;
    }

    const auto minimum = box.text();
    box.setText(maximum);
    box.submit();
    if (box.value() != high)
    {
        return false;
    }

    box.setText(minimum);
    box.submit();
    return box.value() == low;
}

bool checkValues()
{
    SpinBox<int> box;
    if (box.value() || box.minimum() || box.maximum() != 100 || box.singleStep() != 1 || box.text() != "0")
    {
        return false;
    }

    std::vector<int> changes;
    box.valueChanged.connect([&](int n) { changes.push_back(n); });
    box.setValue(-8);
    box.setValue(101);
    box.setRange(-5, 5);
    box.setSingleStep(8);
    box.stepDown();
    box.stepDown();
    box.setRange(-2, -2);
    box.stepUp();
    if (changes != std::vector<int> {100, 5, -3, -5, -2} || box.text() != "-2"
        || !rejects([&] { box.setSingleStep(-1); }) || !rejects([&] { box.setRange(2, 1); }))
    {
        return false;
    }

    box.setRange(-20, -10);
    box.setSingleStep((std::numeric_limits<int>::max)());
    box.stepDown();
    if (box.value() != -20)
    {
        return false;
    }

    box.stepUp();
    if (box.value() != -10)
    {
        return false;
    }

    SpinBox<unsigned char> small;
    small.setRange(0, 255);
    small.setText("250");
    small.submit();
    small.setSingleStep(30);
    small.stepUp();
    if (small.value() != 255 || small.text() != "255" || !rejects([&] { small.setSingleStep(0); }))
    {
        return false;
    }

    small.setValue(3);
    small.setText("-1");
    small.submit();
    small.setText("256");
    small.submit();
    return small.value() == 3 && small.text() == "3";
}

bool checkDecimals()
{
    SpinBox<double> box;
    box.setRange(-2, 2);
    box.setSingleStep(0.25);
    box.setText("-1.25");
    box.submit();
    box.stepUp();
    if (box.value() != -1 || box.text() != "-1")
    {
        return false;
    }

    const double nan      = std::numeric_limits<double>::quiet_NaN();
    const double infinity = std::numeric_limits<double>::infinity();
    if (!rejects([&] { box.setRange(nan, 1); }) || !rejects([&] { box.setSingleStep(infinity); })
        || !rejects([&] { box.setValue(nan); }) || !rejects([&] { box.setValue(-infinity); }))
    {
        return false;
    }

    for (const auto* invalid : {"", "-", "1x", "nan", "inf", "1e9999", "1,25"})
    {
        box.setText(invalid);
        box.submit();
        if (box.value() != -1 || box.text() != "-1")
        {
            return false;
        }
    }

    const auto precise = std::nextafter(1.0, 2.0);
    box.setValue(precise);
    const auto display = box.text();
    box.setValue(0);
    box.setText(display);
    box.submit();
    if (box.value() != precise)
    {
        return false;
    }

    box.setText("0.1");
    box.submit();
    return box.value() == 0.1 && box.text() == "0.1";
}

bool checkInput()
{
    Host         host;
    SpinBox<int> box(&host.root());
    LineEdit     next(&host.root());
    box.resize(box.sizeHint());
    box.setFocus();
    int changes = 0;
    box.valueChanged.connect([&](int) { ++changes; });
    box.selectAll();
    host.textInputEvent("40");
    host.key(KeyEvent::Up);
    if (box.value() != 41 || changes != 1)
    {
        return false;
    }

    host.key(KeyEvent::Down);
    box.selectAll();
    host.textInputEvent("18");
    host.key(KeyEvent::Escape);
    if (box.value() != 40 || box.text() != "40")
    {
        return false;
    }

    box.selectAll();
    host.textInputEvent("999");
    host.key(KeyEvent::Enter);
    if (box.value() != 100 || box.text() != "100")
    {
        return false;
    }

    box.setText("15");
    host.key(KeyEvent::Tab);
    if (host.focusWidget() != &next || box.value() != 15)
    {
        return false;
    }

    box.setFocus();
    box.setText("12x");
    next.setFocus();
    if (box.text() != "15" || changes != 4)
    {
        return false;
    }

    const int        x   = box.size().width() - box.size().height() / 4;
    const MouseEvent top = {
        {x, box.size().height() / 4},
        MouseButton::Left,
        0
    };

    const MouseEvent bottom = {
        {x, box.size().height() * 3 / 4},
        MouseButton::Left,
        0
    };

    host.mousePressEvent(top);
    host.mouseReleaseEvent(bottom);
    if (box.value() != 15)
    {
        return false;
    }

    host.mousePressEvent(top);
    host.mouseReleaseEvent(top);
    if (host.focusWidget() != &box || box.value() != 16)
    {
        return false;
    }

    host.mousePressEvent(bottom);
    host.mouseReleaseEvent(bottom);
    box.setReadOnly(true);
    host.key(KeyEvent::Up);
    host.mousePressEvent(top);
    host.mouseReleaseEvent(top);
    box.setReadOnly(false);
    box.setEnabled(false);
    host.key(KeyEvent::Up);
    host.mousePressEvent(top);
    host.mouseReleaseEvent(top);
    return box.value() == 15 && changes == 6;
}

bool checkLayout()
{
    Host         host;
    SpinBox<int> box(&host.root());
    box.resize({90, 32});
    box.setFocus();
    box.setText(std::string(50, '7'));
    Image   image(box.size());
    Painter painter(image);
    host.render(painter);
    const auto caret = host.inputMethodRect();
    if (box.visualBounds() != box.rect() || caret.isEmpty()
        || caret.right() > box.size().width() - box.size().height() / 2)
    {
        return false;
    }

    box.resize({1, 1});
    host.render(painter);
    box.resize({});
    return host.inputMethodRect().isEmpty();
}
} // namespace

int main()
{
    Application app;
    if (!checkValues() || !checkDecimals())
    {
        return 1;
    }

    if (!checkLimits<signed char>() || !checkLimits<unsigned char>() || !checkLimits<int>() || !checkLimits<long long>()
        || !checkLimits<unsigned long long>() || !checkLimits<float>() || !checkLimits<double>()
        || !checkLimits<long double>())
    {
        return 2;
    }

    if (!checkInput())
    {
        return 3;
    }

    return checkLayout() ? 0 : 4;
}
