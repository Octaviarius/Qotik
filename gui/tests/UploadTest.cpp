#include <qotik/core/Application.h>
#include <qotik/gui/Image.h>
#include <qotik/gui/ImageBrush.h>
#include <qotik/gui/Painter.h>
#include <qotik/gui/PainterPath.h>
#include <stdexcept>

using namespace qotik;

namespace
{
// A prior draw at the same size must never hide a change of source,
// background or position. Compare every pixel against native filtering.
bool checkResampling()
{
    Image source(Size(53, 27)), control(Size(53, 27));
    Image actual(Size(47, 22)), expected(Size(47, 22));
    for (int revision = 0; revision < 3; ++revision)
    {
        // Separate sources let each destination retire its own previous upload.
        for (auto* input : {&source, &control})
        {
            Painter p(*input);
            p.clear(revision == 0 ? Color::Blue : Color::Transparent);
            p.fillRect({3, 1, 43, 22}, Color(170, 31, 53, 127));
            p.fillRect({13, 2, 15, 20}, revision == 2 ? Color::Green : Color::Red);
        }

        for (int frame = 0; frame < 96; ++frame)
        {
            const RectF area(frame % 2 ? 2.f : 3.f, 1, float(21 + frame % 5), 19);
            for (auto* output : {&actual, &expected})
            {
                Painter p(*output);
                p.clear(frame % 3 == 0 ? Color::Black : Color::White);
                if (output == &expected)
                {
                    p.intersectClipRect({1, 0, 46, 22});
                }

                p.drawImage(area, output == &actual ? source : control);
                if (frame == 41)
                {
                    p.fillRect({5, 2, 9, 7}, Color::Green);
                }
            }

            for (int y = 0; y < 22; ++y)
            {
                for (int x = 0; x < 47; ++x)
                {
                    if (actual.pixel({x, y}) != expected.pixel({x, y}))
                    {
                        return false;
                    }
                }
            }
        }
    }

    return true;
}

bool checkLargeResampling()
{
    // A large source leaves room for just one of these native results.
    Image source(Size(1024, 1024)), output(Size(514, 512));
    {
        Painter p(source);
        p.clear(Color::Green);
    }

    for (int width : {512, 512, 512, 512, 511, 511, 511, 512, 512, 512})
    {
        {
            Painter p(output);
            p.clear(Color::Blue);
            p.drawImage({1, 0, float(width), 512}, source);
        }

        if (output.pixel({width, 511}) != Color::Green || output.pixel({width + 1, 511}) != Color::Blue)
        {
            return false;
        }
    }

    return true;
}
} // namespace

int main()
{
    Application app;
    if (!checkResampling())
    {
        return 12;
    }

    if (!checkLargeResampling())
    {
        return 13;
    }

    Image pattern(Size(53, 29)), scaled(Size(28, 19)), reference(Size(28, 19));
    for (int mode : {0, 1, 2, 3})
    {
        {
            Painter p(pattern);
            p.clear(mode == 1 || mode == 2 ? Color::Transparent : Color::Blue);
            p.fillRect({2, 3, 15, 20}, Color(50, 210, 80, 130));
            p.fillRect({20, 4, 14, 23}, Color::Red);
        }

        for (int pass = 0; pass < 10; ++pass)
        {
            const RectF area(3, 2, pass == 8 ? 19.f : 21.f, 15);
            for (auto* output : {&scaled, &reference})
            {
                Painter p(*output);
                if (mode == 2 || mode == 3)
                {
                    p.clear(pass == 6 ? Color::Blue : Color::Green);
                }

                if (output == &reference)
                {
                    // Force the native path without changing any visible pixel.
                    p.intersectClipRect({1, 0, 27, 19});
                }

                p.drawImage(area, pattern);
                if (pass == 2 || pass == 7)
                {
                    p.fillRect({4, 4, 6, 5}, Color::White);
                }
            }

            for (int y = 0; y < 19; ++y)
            {
                for (int x = 0; x < 28; ++x)
                {
                    if (scaled.pixel({x, y}) != reference.pixel({x, y}))
                    {
                        return 8 + mode;
                    }
                }
            }
        }
    }

    Image       source(Size(12, 12)), first(Size(36, 12)), second(Size(12, 12));
    const RectF bounds(0, 0, 12, 12);
    {
        Painter writer(source);
        writer.clear(Color::Red);
    }

    {
        Painter dest(first);
        dest.drawImage(bounds, source);
        dest.drawImage(bounds, source);
        {
            Painter writer(source);
            writer.clear(Color::Blue);
            try
            {
                dest.drawImage(bounds, source);
                return 1;
            }
            catch (const std::logic_error&)
            {
            }
        }

        dest.drawImage({12, 0, 12, 12}, source);
        PainterPath path;
        path.moveTo(24, 0);
        path.lineTo(36, 0);
        path.lineTo(36, 12);
        path.lineTo(24, 12);
        path.closeSubpath();
        dest.fillPath(path, ImageBrush(source));
    }

    if (first.pixel({6, 6}) != Color::Red || first.pixel({18, 6}) != Color::Blue || first.pixel({30, 6}) != Color::Blue)
    {
        return 2;
    }

    {
        Painter dest(second);
        dest.drawImage(bounds, source);
    }

    if (second.pixel({6, 6}) != Color::Blue)
    {
        return 3;
    }

    Image large(Size(513, 256));
    for (int width : {512, 513, 1024, 1025})
    {
        Image      other(Size(width, 1024));
        const auto color = width % 2 == 0 ? Color::Red : Color::Blue;
        {
            Painter writer(large);
            writer.clear(color);
            Painter fill(other);
            fill.clear(Color::White);
        }

        {
            Painter dest(first);
            dest.drawImage(bounds, large);
            dest.drawImage({12, 0, 12, 12}, other);
            dest.drawImage({24, 0, 12, 12}, large);
        }

        if (first.pixel({6, 6}) != color || first.pixel({18, 6}) != Color::White || first.pixel({30, 6}) != color)
        {
            return 6;
        }
    }

    for (int i = 0; i < 20; ++i)
    {
        Image       temp(Size(12, 12));
        const Color color(10, static_cast<unsigned char>(i * 10), 70);
        {
            Painter writer(temp);
            writer.clear(color);
        }

        {
            Painter dest(first);
            dest.drawImage(bounds, temp);
        }

        if (first.pixel({6, 6}) != color)
        {
            return 4;
        }
    }

    {
        Painter dest(first);
        dest.drawImage(bounds, source);
    }

    return first.pixel({6, 6}) != Color::Blue;
}
