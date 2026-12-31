#include <qotik/core/Application.h>
#include <qotik/gui/FontMetrics.h>
#include <qotik/gui/Image.h>
#include <qotik/gui/Painter.h>
#include <vector>
using namespace qotik;
#include <stdexcept>
int main()
{
    Application app;
    Font        small("Segoe UI", 12), large("Segoe UI", 24);
    FontMetrics metrics(small);
    auto        value = metrics.horizontalAdvance("Hello");
    if (value <= 0 || FontMetrics(large).horizontalAdvance("Hello") <= value)
    {
        return 1;
    }

    if (metrics.horizontalAdvance("Hello") != value || metrics.horizontalAdvance("Hello ") <= value)
    {
        return 2;
    }

    Image image(Size(216, 72));
    {
        Painter p(image);
        p.clear(Color::Transparent);
        p.setFont(small);
        p.setPen(Color::Red);
        p.drawText(Rect(0, 0, 100, 24), Alignment::Left, "Hello");
        p.drawText(Rect(0, 24, 100, 24), Alignment::Right, "Hello");
        p.setPen(Color::Blue);
        p.drawText(Rect(110, 24, 100, 24), Alignment::Left, "Hello");
        p.drawText(Rect(0, 48, 210, 24), Alignment::Right, "Hello");
    }

    auto ink = [&](int left, int top, bool blue) {
        for (int x = left; x < left + 40; ++x)
        {
            for (int y = top; y < top + 24; ++y)
            {
                auto c = image.pixel({x, y});
                if (c.alpha() > 128 && (blue ? c.blue() : c.red()) > 128)
                {
                    return true;
                }
            }
        }

        return false;
    };

    if (!ink(0, 0, false) || !ink(60, 24, false) || !ink(110, 24, true) || !ink(170, 48, true) || ink(0, 24, false))
    {
        return 3;
    }

    std::vector<float> advances;
    for (int i = 0; i < 1024; ++i)
    {
        const auto line = std::to_string(i) + u8" \u042f ";
        advances.push_back(metrics.horizontalAdvance(line));
    }

    for (int i = 1023; i >= 0; --i)
    {
        const auto line = std::to_string(i) + u8" \u042f ";
        if (metrics.horizontalAdvance(line) != advances[i])
        {
            return 6;
        }
    }

    if (FontMetrics(large).horizontalAdvance("Hello") <= value || metrics.horizontalAdvance("") != 0
        || metrics.horizontalAdvance(std::string(65, 'W')) <= metrics.horizontalAdvance(std::string(64, 'W')))
    {
        return 7;
    }

    if (metrics.horizontalAdvance("Hello") != value)
    {
        return 4;
    }

    try
    {
        metrics.horizontalAdvance("\xff");
        return 5;
    }
    catch (const std::invalid_argument&)
    {
    }

    return 0;
}
