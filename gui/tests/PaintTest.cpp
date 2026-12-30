#include <qotik/gui/Brush.h>
#include <qotik/gui/Pen.h>
using namespace qotik;

static_assert(!Brush().isEnabled(), "empty fill");
static_assert(Pen().isEnabled(), "default outline");
static_assert(!Pen(Color::Blue, 0).isEnabled(), "disabled outline");

int main()
{
    Pen   pen(Color::Blue, 2.5f);
    Brush brush(pen.color());
    pen.setWidth(0);
    pen.setColor(Color::Red);
    return brush.color() == Color::Blue && !pen.isEnabled() && pen.color() == Color::Red ? 0 : 1;
}
