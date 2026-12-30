#include <qotik/core/Application.h>
#include <qotik/gui/PaintTarget.h>
#include <qotik/gui/Painter.h>
#include <qotik/gui/Window.h>
#include <stdexcept>
#include <type_traits>

using namespace qotik;

static_assert(std::is_trivially_copyable<PaintTarget>::value, "A target is a borrowed view");
static_assert(sizeof(PaintTarget) == sizeof(void*), "A target only needs a surface pointer");
static_assert(std::is_convertible<Window&, PaintTarget>::value, "Windows adapt implicitly");
static_assert(!std::is_constructible<PaintTarget, Window&&>::value, "Do not borrow a temporary window");

namespace
{
bool rejectsPainter(PaintTarget target)
{
    try
    {
        Painter invalid(target);
    }
    catch (const std::logic_error&)
    {
        return true;
    }

    return false;
}

bool draw(PaintTarget target, Rect damage)
{
    Painter painter(target);
    painter.clear(Color::White);
    painter.fillRect(target.rect(), Color::Blue);
    return painter.target().rect() == target.rect() && painter.clipRect() == RectF(damage) && rejectsPainter(target);
}

struct Probe : Window
{
    bool valid = false;

    void paintEvent(const PaintEvent& event) override
    {
        valid = draw(*this, event.rect);
    }
};
} // namespace

int main()
{
    Application app;
    Probe       window;
    PaintTarget target(window);
    const auto  copy = target;
    if (!rejectsPainter(target) || target.size() != window.size())
    {
        return 1;
    }

    window.resize(320, 200);
    if (copy.rect() != Rect(0, 0, 320, 200))
    {
        return 2;
    }

    window.show();
    app.eventLoop().processEvents();
    app.eventLoop().processEvents();
    if (!window.valid || !rejectsPainter(copy))
    {
        return 3;
    }

    window.valid = false;
    window.update({5, 6, 32, 48});
    app.eventLoop().processEvents();
    return window.valid ? 0 : 4;
}
