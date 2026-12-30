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
} // namespace qotik
