#include "WidgetLoop.h"

#include <qotik/widgets/StatusBar.h>
namespace qotik
{
StatusBar::StatusBar(Widget* parent)
    : Widget(parent)
    , m_timer(detail::widgetLoop())
{
    SizePolicy policy;
    policy.vertical = Policy::Fixed;
    setSizePolicy(policy);
    policy.horizontal = Policy::Expanding;
    m_label.setSizePolicy(policy);
    setLayout<BoxLayout>(Orientation::Horizontal, 8, Margins(4, 4, 4, 4));
    m_timer.timeout.connect([this] { m_label.setText(m_text); });
}
} // namespace qotik
