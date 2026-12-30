#include <qotik/core/Application.h>
#include <qotik/gui/FontMetrics.h>
#include <qotik/gui/Painter.h>
#include <qotik/gui/PainterPath.h>
#include <qotik/gui/Window.h>

using namespace qotik;

namespace
{
class ShapeWindow : public Window
{
public:
    ShapeWindow()
    {
        setTitle("Qotik Gui");
        resize(560, 360);
        buildPath();
    }

    bool painted = false;

private:
    void buildPath()
    {
        m_path.clear();
        if (m_index == 0)
        {
            m_path.moveTo(32, 0);
            m_path.lineTo(232, 0);
            m_path.lineTo(200, 68);
            m_path.lineTo(0, 68);
        }
        else if (m_index == 1)
        {
            m_path.moveTo(34, 0);
            m_path.lineTo(198, 0);
            m_path.arcTo({164, 0, 68, 68}, 90, -180);
            m_path.lineTo(34, 68);
            m_path.arcTo({0, 0, 68, 68}, 270, -180);
        }
        else
        {
            m_path.moveTo(0, 12);
            m_path.cubicTo({64, -24}, {158, 40}, {232, 0});
            m_path.lineTo(232, 56);
            m_path.cubicTo({158, 92}, {64, 28}, {0, 68});
        }

        m_path.closeSubpath();
    }

    static PointF origin(Rect bounds)
    {
        return RectF(bounds).center() - PointF(116, 34);
    }

    void advance()
    {
        m_index = (m_index + 1) % 3;
        buildPath();
        update();
    }

    void mousePressEvent(const MouseEvent& event) override
    {
        if (event.button == MouseButton::Left && m_path.contains(PointF(event.position) - origin(rect())))
        {
            m_pressed = true;
            update();
        }
    }

    void mouseReleaseEvent(const MouseEvent& event) override
    {
        if (event.button == MouseButton::Left && m_pressed)
        {
            m_pressed = false;
            if (m_path.contains(PointF(event.position) - origin(rect())))
            {
                advance();
            }
            else
            {
                update();
            }
        }
    }

    void keyPressEvent(const KeyEvent& event) override
    {
        if (event.key == ' ' && !event.repeat)
        {
            advance();
        }
    }

    void paintEvent(const PaintEvent&) override
    {
        draw(*this);
        painted = true;
    }

    void draw(PaintTarget target) const
    {
        const Color ink     = Color::fromRgb(0x152642);
        const Color accent  = Color::fromRgb(0x3054d8);
        const char* names[] = {"Slanted", "Rounded", "Curved"};
        Painter     painter(target);
        painter.clear(Color::fromRgb(0xf5f7fc));
        const PointF offset = origin(target.rect());
        painter.translate(offset.x(), offset.y());

        Font title("Segoe UI", 30);
        title.setBold(true);
        painter.setFont(title);
        painter.setPen(ink);
        painter.drawText({0, -82, 232, 54}, Alignment::Center, names[m_index]);

        painter.save();
        painter.translate(0, m_pressed ? 2.f : 0.f);
        painter.fillPath(m_path, Brush(m_pressed ? ink : accent));
        painter.setPen(Color::White);
        painter.setFont(Font("Segoe UI", 18));
        painter.drawText({0, 0, 232, 68}, Alignment::Center, "Next shape");
        painter.restore();

        painter.setPen(Pen(Color::Transparent));
        for (int i = 0; i < 3; ++i)
        {
            painter.setBrush(i == m_index ? accent : Color::fromRgb(0xc0c9dc));
            painter.drawEllipse({94.f + 18 * i, 102, 8, 8});
        }

        const Font caption("Segoe UI", 14);
        painter.setFont(caption);
        painter.setPen(ink);
        const float h = FontMetrics(caption).height();
        painter.drawText({-40, 126, 312, h + 4}, Alignment::Center, "Click the shape or press Space");
    }

    PainterPath m_path;
    int         m_index   = 0;
    bool        m_pressed = false;
};
} // namespace

int main(int argc, char** argv)
{
    Application app;
    ShapeWindow window;
    window.show();
    if (argc == 2 && std::string(argv[1]) == "--smoke")
    {
        app.eventLoop().post([&] { app.quit(window.painted ? 0 : 1); });
    }

    return app.exec();
}
