#include <qotik/gui/Painter.h>
#include <qotik/widgets/Frame.h>
namespace qotik
{
Frame::Frame(Widget* parent)
    : Widget(parent)
{
    bordered.changed.connect([this](bool) { update(); });
}

void Frame::paintEvent(Painter& painter)
{
    const auto& s = style();
    s.drawPanel(painter, rect(), states());
    if (bordered.value())
    {
        painter.strokePathInside(s.outline(Primitive::Panel, rect()), Pen(s.palette.border, s.metrics.borderWidth));
    }
}

Frame::~Frame() = default;
} // namespace qotik
