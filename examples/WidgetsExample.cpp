#include <algorithm>
#include <cctype>
#include <qotik/core/Application.h>
#include <qotik/gui/Gradient.h>
#include <qotik/gui/Painter.h>
#include <qotik/gui/Shape.h>
#include <qotik/widgets/Button.h>
#include <qotik/widgets/CheckBox.h>
#include <qotik/widgets/CommonStyle.h>
#include <qotik/widgets/Label.h>
#include <qotik/widgets/StyleRegistry.h>
#include <qotik/widgets/WidgetWindow.h>
#include <stdexcept>

using namespace qotik;

namespace
{
class Backdrop : public Widget
{
public:
    using Widget::Widget;

    PartId hitTest(Point) const override
    {
        return None;
    }

protected:
    void paintEvent(Painter& painter) override
    {
        const auto     bounds = RectF(rect());
        const float    w = bounds.width(), h = bounds.height();
        const Gradient sky = {
            {                    0,                             0},
            {                    w,                             h},
            0,
            {{0, palette().window}, {1, Color::fromRgb(0x671f86)}}
        };

        painter.fillPath(Shape::rectangle().outline(bounds), sky);
        painter.setPen(Color::Transparent);
        painter.setBrush(Color::fromRgb(0x13859d));
        painter.drawEllipse({w * .58f, -h * .21f, w * .56f, h * .70f});
        painter.setBrush(Color::fromRgb(0xbe526f));
        painter.drawEllipse({-w * .10f, h * .33f, w * .53f, h * .52f});
        painter.setBrush(Color::fromRgb(0x6439c7));
        painter.drawEllipse({w * .32f, h * .46f, w * .48f, h * .52f});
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

        StyleOption option;
        initStyleOption(option);
        style().drawPrimitive(painter, Primitive::Panel, option);
        option.rect = {20, bounds.height() / 2, bounds.width() - 40, 1};
        style().drawPrimitive(painter, Primitive::Separator, option);
    }
};

class Showcase : public WidgetWindow
{
public:
    explicit Showcase(const std::string& initial)
    {
        const auto it = std::find(m_names.begin(), m_names.end(), initial);
        if (it != m_names.end())
        {
            m_index = static_cast<std::size_t>(it - m_names.begin());
        }

        setTitle("Qotik Widgets");
        m_title.setAlignment(Alignment::Center);
        m_hint.setAlignment(Alignment::Center);
        m_hint.setText("Tab to move focus    /    Space to activate");
        m_next.setText("Next style");
        m_enabled.setText("Enable button");
        m_enabled.setChecked(true);
        m_dark.setText("Dark mode");
        m_next.clicked.connect([this] {
            m_index = (m_index + 1) % m_names.size();
            selectStyle();
        });

        m_enabled.toggled.connect([this](bool on) { m_next.setEnabled(on); });
        m_dark.toggled.connect([this](bool) { applyPalette(); });
        selectStyle();
        resize(480, 430);
    }

    bool check()
    {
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
        if (m_index != 1)
        {
            return false;
        }

        m_dark.click();
        const auto background = root().palette().window;
        for (std::size_t i = 0; i < m_names.size(); ++i)
        {
            const Point corner = m_next.mapToWindow({2, 2});
            const bool  hit    = widgetAt(corner).widget == &m_next;
            const auto& key    = m_names[m_index];
            if (m_backdrop.isVisible() != (key == "glassmorphism") || (key == "windows-classic" && !hit)
                || ((key == "aqua" || key == "material-3") && hit) || root().palette().window != background
                || &m_dark.style() != m_style.get())
            {
                return false;
            }

            m_next.click();
        }

        m_enabled.click();
        m_next.click();
        return m_index == 1 && !m_next.isEnabled() && m_dark.isChecked() && m_options.painted;
    }

private:
    void selectStyle()
    {
        const auto& name     = m_names.at(m_index);
        auto        selected = StyleRegistry::create(name);
        if (!selected)
        {
            throw std::logic_error("Cannot create style " + name);
        }

        selected->font = Font("Segoe UI", 16);
        selected.swap(m_style);
        m_backdrop.setVisible(name == "glassmorphism");
        applyPalette();
        std::string title = name;
        for (std::size_t i = 0; i < title.size(); ++i)
        {
            if (title[i] == '-')
            {
                title[i] = ' ';
            }
            else if (!i || title[i - 1] == ' ')
            {
                title[i] = static_cast<char>(std::toupper(static_cast<unsigned char>(title[i])));
            }
        }

        m_title.setText(name == "gtk" ? "GTK" : name == "xp-luna" ? "XP Luna" : title);
    }

    void applyPalette()
    {
        Palette colors = m_style->defaultPalette();
        if (m_dark.isChecked())
        {
            colors.window          = Color::fromRgb(0x121929);
            colors.panel           = Color::fromRgb(0x202c42);
            colors.field           = Color::fromRgb(0x172034);
            colors.text            = Color::fromRgb(0xf5f8ff);
            colors.border          = Color::fromRgb(0x475873);
            colors.muted           = Color::fromRgb(0xa6b7cd);
            colors.caret           = colors.text;
            colors.onAccent        = Palette().onAccent;
            colors.accent          = Palette().accent;
            colors.selection       = colors.accent.normal;
            colors.onSelection     = colors.onAccent;
            colors.textSelection   = Color::fromRgb(0x405479);
            colors.accent.disabled = Color::fromRgb(0x46516a);
        }

        m_colors = colors;
        root().setPalette(&m_colors);
        root().setStyle(m_style.get());

        m_heading.font = Font("Segoe UI", 36);
        m_heading.font.setBold(true);
        m_title.setStyle(&m_heading);

        m_hintColors      = colors;
        m_hintColors.text = colors.muted;
        m_caption.font    = Font("Segoe UI", 14);
        m_hint.setStyle(&m_caption);
        m_hint.setPalette(&m_hintColors);
    }

    void layoutWidgets() override
    {
        const auto center = rect().center();
        const int  width  = (std::max)(0, (std::min)(320, rect().width() - 32));
        const int  left   = center.x() - width / 2;
        const int  top    = (std::max)(0, center.y() - 166);
        m_backdrop.setGeometry(rect());
        m_title.setGeometry({left, top, width, 54});
        m_next.setGeometry({left, top + 82, width, 60});
        m_options.setGeometry({left, top + 170, width, 112});
        const int inner = (std::max)(0, width - 44);
        m_enabled.setGeometry({22, 8, inner, 40});
        m_dark.setGeometry({22, 64, inner, 40});
        m_hint.setGeometry({left, top + 306, width, 26});
    }

    const std::vector<std::string> m_names = StyleRegistry::names();
    Palette                        m_colors, m_hintColors;

    std::unique_ptr<Style> m_style;
    CommonStyle            m_heading, m_caption;
    Backdrop               m_backdrop {&root()};
    Label                  m_title {&root()};
    Button                 m_next {&root()};
    Options                m_options {&root()};
    CheckBox               m_enabled {&m_options};
    CheckBox               m_dark {&m_options};
    Label                  m_hint {&root()};
    std::size_t            m_index = 0;
};
} // namespace

int main(int argc, char** argv)
{
    Application app;
    Showcase    window(argc == 2 ? argv[1] : "");
    window.show();
    if (argc == 2 && std::string(argv[1]) == "--smoke")
    {
        app.eventLoop().post([&] { app.quit(window.check() ? 0 : 1); });
    }

    return app.exec();
}
