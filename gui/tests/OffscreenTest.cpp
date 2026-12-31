#include <limits>
#include <qotik/core/Application.h>
#include <qotik/gui/Gradient.h>
#include <qotik/gui/Image.h>
#include <qotik/gui/Painter.h>
#include <qotik/gui/PainterPath.h>
#include <stdexcept>

using namespace qotik;

namespace
{
bool checkClippedText()
{
    Image image(Size(64, 40)), reference(image.size());
    for (int pass = 0; pass < 19; ++pass)
    {
        for (auto* target : {&image, &reference})
        {
            Painter p(*target);
            p.clear(pass % 2 ? Color::Blue : Color::Red);
            if (target == &reference)
            {
                // Exercise the same scene with a native session already open.
                p.fillRect({0, 0, 1, 1}, Color::Transparent);
            }

            if (pass > 14)
            {
                p.translate(6, 1);
            }

            p.intersectClipRect({pass == 8 ? 6.5f : 6.f, 4, 30, 20});
            if (pass == 9)
            {
                p.clear(Color::Green);
            }
            else
            {
                p.fillRect({0, 0, 55, 30}, pass == 5 ? Color::Green : Color::White);
            }

            if (pass == 10)
            {
                p.fillRect({9, 7, 12, 9}, Color::Blue);
            }

            p.setFont(Font("Segoe UI", pass == 7 ? 17.f : 14.f));
            p.setPen(pass == 6 ? Color::Blue : Color::Black);
            p.drawText({pass == 4 ? 10.f : 7.f, 1, 30, 24}, pass == 3 ? "XY" : "Test");
            if (pass == 11)
            {
                p.drawText({11, 2, 28, 20}, "X");
            }

            p.setPen(Pen(Color::Red, pass == 12 ? 9.f : 1.f));
            p.drawLine({0, 27}, {57, 27});
            p.drawLine({39, 2}, {39, 39});
        }

        for (int y = 0; y < image.size().height(); ++y)
        {
            for (int x = 0; x < image.size().width(); ++x)
            {
                if (image.pixel({x, y}) != reference.pixel({x, y}))
                {
                    return false;
                }
            }
        }
    }

    return true;
}
} // namespace

int main()
{
    Application app;
    if (!checkClippedText())
    {
        return 11;
    }

    Image       flat(Size(71, 29));
    const Color ink(15, 127, 218);
    {
        Painter p(flat);
        p.clear(Color::Red);
        p.fillRect({0, 0, 71, 29}, ink);
    }

    {
        Painter p(flat);
        p.save();
        p.translate(4, 5);
    }

    if (flat.pixel({70, 28}) != ink || flat.pixel({0, 0}) != ink)
    {
        return 6;
    }

    {
        Painter p(flat);
        p.clear(Color::Green);
        p.translate(3, 4);
        p.save();
        p.intersectClipRect({0, 0, 12, 13});
        p.fillRect({0, 0, 71, 29}, Color::Blue);
        p.restore();
        p.fillRect({18, 3, 2, 3}, ink);
    }

    if (flat.pixel({3, 4}) != Color::Blue || flat.pixel({2, 4}) != Color::Green || flat.pixel({21, 7}) != ink
        || flat.pixel({70, 28}) != Color::Green)
    {
        return 7;
    }

#ifdef _WIN32
    // Clipping a NaN coordinate must not replace it with the image edges.
    {
        Painter p(flat);
        p.clear(ink);
        const float invalid = std::numeric_limits<float>::quiet_NaN();
        p.fillRect({invalid, 3, 1, 1}, Color::Red);
        p.fillRect({5, invalid, 1, 1}, Color::Green);
        p.fillRect({1, 1, 1, 1}, Color::Blue);
    }

    if (flat.pixel({11, 3}) != ink || flat.pixel({5, 7}) != ink || flat.pixel({1, 1}) != Color::Blue)
    {
        return 10;
    }
#endif

    Image stripes(Size(103, 57)), reference(Size(103, 57));
    for (auto* out : {&stripes, &reference})
    {
        {
            Painter p(*out);
            p.clear(Color::Green);
            if (out == &reference)
            {
                // An empty native draw starts a Direct2D session.
                p.fillRect({0, 0, 1, 1}, Color::Transparent);
            }

            for (int x = -2; x < 103; x += 7)
            {
                p.fillRect({float(x), 4, 5, 52}, Color(22, 33, static_cast<unsigned char>(x + 40)));
            }
        }

        {
            Painter p(*out);
            if (out == &reference)
            {
                p.fillRect({0, 0, 1, 1}, Color::Transparent);
            }

            p.fillRect({41, 3, 8, 43}, Color::White);
            p.fillRect({3.5f, 1.25f, 55, 31}, Color(0, 0, 255, 124));
            p.fillRect({23, 24, 28, 9}, Color::Red);
        }
    }

    for (int y = 0; y < 57; ++y)
    {
        for (int x = 0; x < 103; ++x)
        {
            if (stripes.pixel({x, y}) != reference.pixel({x, y}))
            {
                return 8;
            }
        }
    }

    Image patch(Size(3, 2)), output(Size(21, 18));
    {
        Painter p(patch);
        p.clear(Color::Red);
        p.fillRect({2, 1, 1, 1}, Color::Blue);
    }

    for (int i = 0; i < 8; ++i)
    {
        {
            Painter p(output);
            p.clear(i % 2 ? Color::Green : Color::White);
        }

        {
            Painter p(output);
            if (i == 6)
            {
                p.intersectClipRect({2, 2, 3, 3});
            }

            p.drawImage({2, 2, 17, 11}, patch);
        }

        if (output.pixel({2, 2}) != Color::Red || output.pixel({18, 12}) != (i == 6 ? Color::White : Color::Blue)
            || output.pixel({0, 0}) != (i % 2 ? Color::Green : Color::White))
        {
            return 9;
        }
    }

    Image source(Size(8, 8));
    Image dest(Size(16, 16));
    if (source.pixel({}) != Color::Transparent)
    {
        return 1;
    }

    {
        Painter p(source);
        p.fillRect({0, 0, 8, 8}, Color::Blue);
        try
        {
            source.pixel({});
            return 2;
        }
        catch (const std::logic_error&)
        {
        }

        try
        {
            Painter nested(source);
            return 3;
        }
        catch (const std::logic_error&)
        {
        }
    }

    {
        Painter p(dest);
        p.drawImage({0, 0, 16, 16}, source);
        p.translate(8, 8);
        p.rotate(90);
        p.fillRect({0, 0, 4, 4}, Color::Green);
    }

    if (dest.pixel({5, 9}) != Color::Green || dest.pixel({10, 10}) != Color::Blue)
    {
        return 4;
    }

    {
        Painter     p(source);
        PainterPath path;
        path.moveTo(0, 0);
        path.lineTo(8, 0);
        path.lineTo(8, 8);
        path.lineTo(0, 8);
        path.closeSubpath();
        Gradient fill = {
            {              0,                0},
            {              8,                0},
            0,
            {{0, Color::Red}, {1, Color::Blue}}
        };

        p.fillPath(path, fill);
    }

    return source.pixel({1, 1}).red() > source.pixel({6, 1}).red() ? 0 : 5;
}
