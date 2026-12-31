#include <qotik/widgets/ScrollArea.h>

namespace qotik
{
ScrollArea::ScrollArea(Widget* parent)
    : Widget(parent)
{
    m_horizontal.valueChanged.connect([this](int) { reposition(); });
    m_vertical.valueChanged.connect([this](int) { reposition(); });
    arrange();
}

void ScrollArea::setContentSize(Size extent)
{
    m_fit = false;
    m_content.resize(extent);
    arrange();
}

void ScrollArea::reposition()
{
    m_content.move({-m_horizontal.value(), -m_vertical.value()});
}

void ScrollArea::wheelEvent(const WidgetMouseEvent& event)
{
    if (m_vertical.isVisible())
    {
        m_vertical.scroll(event.wheelDelta);
    }
    else if (m_horizontal.isVisible())
    {
        m_horizontal.scroll(event.wheelDelta);
    }
    else
    {
        Widget::wheelEvent(event);
    }
}

void ScrollArea::arrange()
{
    auto      content = m_fit ? m_content.preferredSize() : m_content.size();
    const int bar = (std::min)(int(style().metric(Metric::IndicatorSize)), (std::min)(size().width(), size().height()));
    int       w = size().width(), h = size().height();
    bool      vertical    = content.height() > h;
    const bool horizontal = content.width() > w - (vertical ? bar : 0);
    if (horizontal)
    {
        h -= bar;
    }

    vertical = content.height() > h;
    if (vertical)
    {
        w -= bar;
    }

    if (m_fit)
    {
        content = Size((std::max)(w, content.width()), (std::max)(h, content.height()));
        m_content.resize(content);
    }

    m_viewport.resize({w, h});
    m_horizontal.setVisible(horizontal);
    m_vertical.setVisible(vertical);
    m_horizontal.setGeometry({0, h, w, bar});
    m_vertical.setGeometry({w, 0, bar, h});
    m_horizontal.setPageSize(w);
    m_vertical.setPageSize(h);
    m_horizontal.setRange(0, (std::max)(0, content.width() - w));
    m_vertical.setRange(0, (std::max)(0, content.height() - h));
    reposition();
}

ScrollArea::~ScrollArea() = default;
} // namespace qotik
