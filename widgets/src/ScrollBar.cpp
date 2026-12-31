#include <cmath>
#include <qotik/widgets/ScrollBar.h>
namespace qotik
{

void ScrollBar::scroll(int delta)
{
    const long long amount = m_remainder + static_cast<long long>(delta) * (std::max)(1, m_page / 5);
    m_remainder            = static_cast<int>(amount % 120);
    const long long next   = value() - amount / 120;
    setValue(static_cast<int>((std::min<long long>)(maximum(), (std::max<long long>)(minimum(), next))));
}

ScrollBar::ScrollBar(Widget* parent, Orientation direction)
    : Slider(parent, direction)
{
}

ScrollBar::~ScrollBar() = default;
} // namespace qotik
