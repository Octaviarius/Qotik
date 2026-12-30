#include <qotik/core/Application.h>
#include <qotik/gui/FontMetrics.h>
#include <qotik/gui/Painter.h>
#include <qotik/gui/Window.h>

using namespace qotik;

struct Probe : Window
{
    bool painted = false;

    void paintEvent(const PaintEvent&) override
    {
        Painter painter(*this);
        painter.save();
        Font font("Segoe UI", 18);
        font.setBold(true);
        painter.setFont(font);
        painter.drawText(rect(), Alignment::Center, u8"Qotik \u041f\u0440\u0438\u0432\u0435\u0442");
        painter.restore();
        painted = painter.font() == Font();
    }
};

int main()
{
    Application       app;
    FontMetrics       normal(Font {});
    const std::string sample = u8"25 \u00b0C \u0422\u0435\u0441\u0442";
    if (normal.ascent() <= 0 || normal.descent() < 0 || normal.boundingRect(sample).isEmpty()
        || normal.horizontalAdvance(sample + " ") <= normal.horizontalAdvance(sample))
    {
        return 1;
    }

    try
    {
        normal.horizontalAdvance("\xff");
        return 2;
    }
    catch (const std::invalid_argument&)
    {
    }

    Probe p;
    p.show();
    app.eventLoop().processEvents();
    app.eventLoop().processEvents();
    return p.painted ? 0 : 3;
}
