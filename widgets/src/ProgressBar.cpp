#include <cmath>
#include <qotik/widgets/ProgressBar.h>
namespace qotik
{
void ProgressBar::paintEvent(Painter& painter)
{
    style().drawControl(painter, Control::ProgressBar, rangeOption());
}

ProgressBar::ProgressBar(Widget* parent)
    : RangeWidget(parent)
{
}

ProgressBar::~ProgressBar() = default;
} // namespace qotik
