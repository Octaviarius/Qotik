#include <qotik/gui/Painter.h>
#include <qotik/widgets/WidgetWindow.h>

namespace qotik
{
WidgetWindow::WidgetWindow()
{
    m_root.m_host = this;
    m_root.setGeometry(rect());
}

WidgetWindow::~WidgetWindow()
{
    m_root.m_host = nullptr;
}

void WidgetWindow::resizeEvent(const ResizeEvent&)
{
    m_root.setGeometry(rect());
    layoutWidgets();
}

void WidgetWindow::paintEvent(const PaintEvent&)
{
    Painter painter(*this);
    painter.clear(Color::White);
    m_root.render(painter);
}
} // namespace qotik
