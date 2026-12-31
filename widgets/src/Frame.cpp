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
    StyleOption option;
    initStyleOption(option);
    option.states.setFlag(State::Bordered, bordered.value());
    style().drawControl(painter, Control::Frame, option);
}

Frame::~Frame() = default;
} // namespace qotik
