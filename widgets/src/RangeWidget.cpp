#include <qotik/widgets/RangeWidget.h>
#include <stdexcept>
namespace qotik
{
RangeWidget::RangeWidget(Widget* parent)
    : Widget(parent)
{
}

void RangeWidget::setRange(int low, int high)
{
    if (high < low)
    {
        throw std::invalid_argument("Reversed range");
    }

    if (m_min == low && m_max == high)
    {
        return;
    }

    m_min = low;
    m_max = high;
    update();
    setValue(m_value);
}

void RangeWidget::setValue(int next)
{
    next = (std::min)(m_max, (std::max)(m_min, next));
    if (next == m_value)
    {
        return;
    }

    m_value = next;
    update();
    valueChanged(next);
}
} // namespace qotik
