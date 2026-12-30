#include <algorithm>
#include <qotik/core/Application.h>
#include <qotik/gui/Painter.h>
#include <qotik/widgets/Button.h>
#include <qotik/widgets/CheckBox.h>
#include <qotik/widgets/Label.h>
#include <qotik/widgets/WidgetWindow.h>

using namespace qotik;

namespace
{
// Only the outline changes. Button painting, focus and picking all use it.
class ShapeStyle : public Style
{
public:
    bool slanted = false;

    PainterPath outline(Primitive element, Rect bounds) const override
    {
        if (element != Primitive::Button || !slanted || bounds.isEmpty())
        {
            return Style::outline(element, bounds);
        }

        const RectF r(bounds);
        const float cut = (std::min)(r.height() * 0.48f, r.width() * 0.25f);
        PainterPath path;
        path.moveTo(r.left() + cut, r.top());
        path.lineTo(r.right(), r.top());
        path.lineTo(r.right() - cut, r.bottom());
        path.lineTo(r.left(), r.bottom());
        path.closeSubpath();
        return path;
    }
};

class Options : public Widget
{
public:
    using Widget::Widget;
    bool painted = false;

protected:
    void paintEvent(Painter& painter) override
    {
        painted           = true;
        const auto bounds = rect();
        style().drawPanel(painter, bounds, states());
        style().drawSeparator(painter, {20, bounds.height() / 2, bounds.width() - 40, 1}, states());
    }
};

class Showcase : public WidgetWindow
{
public:
    Showcase()
    {
        setTitle("Qotik Widgets");
        m_title.setAlignment(Alignment::Center);
        m_hint.setAlignment(Alignment::Center);
        m_hint.setText("Tab to move focus    /    Space to activate");
        m_next.setText("Next shape");
        m_enabled.setText("Enable button");
        m_enabled.setChecked(true);
        m_dark.setText("Dark mode");
        m_next.clicked.connect([this] {
            m_index = (m_index + 1) % 3;
            applyTheme();
        });

        m_enabled.toggled.connect([this](bool on) { m_next.setEnabled(on); });
        m_dark.toggled.connect([this](bool) { applyTheme(); });
        applyTheme();
        resize(480, 430);
    }

    bool check()
    {
        const Point corner = m_next.mapToWindow({2, 2});
        if (widgetAt(corner).widget == &m_next)
        {
            return false;
        }

        mouseMoveEvent({m_next.mapToWindow(m_next.rect().center()), MouseButton::None, 0});
        if (!m_next.isHovered() || !m_next.states().testFlag(State::Hovered))
        {
            return false;
        }

        mouseLeaveEvent();
        m_next.setFocus();
        const KeyEvent space = {KeyEvent::Space, false, false, false, false};
        keyPressEvent(space);
        keyReleaseEvent(space);
        if (m_index != 1 || widgetAt(corner).widget == &m_next)
        {
            return false;
        }

        m_next.click();
        if (widgetAt(corner).widget != &m_next)
        {
            return false;
        }

        m_enabled.click();
        m_next.click();
        m_dark.click();
        return m_index == 2 && !m_next.isEnabled() && m_dark.isChecked() && m_options.painted;
    }

private:
    void applyTheme()
    {
        const char*    names[]   = {"Rounded", "Slanted", "Square"};
        const unsigned accents[] = {0x3856d8, 0x087d71, 0xbc4a23};
        const unsigned hovers[]  = {0x526ff0, 0x119582, 0xd86035};
        const unsigned down[]    = {0x223799, 0x055c54, 0x923318};
        Palette        colors;
        if (m_dark.isChecked())
        {
            colors.window          = Color::fromRgb(0x121929);
            colors.panel           = Color::fromRgb(0x202c42);
            colors.field           = Color::fromRgb(0x172034);
            colors.text            = Color::fromRgb(0xf5f8ff);
            colors.border          = Color::fromRgb(0x475873);
            colors.muted           = Color::fromRgb(0xa6b7cd);
            colors.accent.disabled = Color::fromRgb(0x46516a);
        }

        colors.accent.normal   = Color::fromRgb(accents[m_index]);
        colors.accent.hovered  = Color::fromRgb(hovers[m_index]);
        colors.accent.pressed  = Color::fromRgb(down[m_index]);
        m_theme.palette        = colors;
        m_theme.font           = Font("Segoe UI", 16);
        m_theme.metrics.radius = m_index == 0 ? 32.f : 0.f;
        m_theme.slanted        = m_index == 1;
        root().setStyle(&m_theme);

        m_heading.palette = colors;
        m_heading.font    = Font("Segoe UI", 36);
        m_heading.font.setBold(true);
        m_title.setStyle(&m_heading);
        m_title.setText(names[m_index]);

        m_caption.palette      = colors;
        m_caption.palette.text = m_dark.isChecked() ? colors.muted : Color::fromRgb(0x55647f);
        m_caption.font         = Font("Segoe UI", 14);
        m_hint.setStyle(&m_caption);

        m_optionsStyle.palette            = colors;
        m_optionsStyle.font               = m_theme.font;
        m_optionsStyle.metrics.radius     = 5;
        m_optionsStyle.metrics.focusWidth = 1;
        m_optionsStyle.metrics.spacing    = 12;
        m_options.setStyle(&m_optionsStyle);
    }

    void layoutWidgets() override
    {
        const auto center = rect().center();
        const int  width  = (std::max)(0, (std::min)(320, rect().width() - 32));
        const int  left   = center.x() - width / 2;
        const int  top    = (std::max)(0, center.y() - 166);
        m_title.setGeometry({left, top, width, 54});
        m_next.setGeometry({left, top + 82, width, 60});
        m_options.setGeometry({left, top + 170, width, 112});
        const int inner = (std::max)(0, width - 44);
        m_enabled.setGeometry({22, 8, inner, 40});
        m_dark.setGeometry({22, 64, inner, 40});
        m_hint.setGeometry({left, top + 306, width, 26});
    }

    ShapeStyle m_theme;
    Style      m_heading, m_caption, m_optionsStyle;
    Label      m_title {&root()};
    Button     m_next {&root()};
    Options    m_options {&root()};
    CheckBox   m_enabled {&m_options};
    CheckBox   m_dark {&m_options};
    Label      m_hint {&root()};
    int        m_index = 0;
};
} // namespace

int main(int argc, char** argv)
{
    Application app;
    Showcase    window;
    window.show();
    if (argc == 2 && std::string(argv[1]) == "--smoke")
    {
        app.eventLoop().post([&] { app.quit(window.check() ? 0 : 1); });
    }

    return app.exec();
}
