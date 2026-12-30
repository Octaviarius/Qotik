#include <cmath>
#include <qotik/widgets/ProgressBar.h>
namespace qotik
{
void ProgressBar::paintEvent(Painter& painter)
{
    style().drawTrack(painter, rect(), states());
    Rect fill = rect();
    fill.setWidth(static_cast<int>(std::round(fill.width() * fraction())));
    style().drawProgress(painter, fill, states());
}
} // namespace qotik
