#include "../src/Theme.h"

#include <qotik/core/Application.h>
#include <qotik/gui/Gradient.h>
#include <qotik/gui/Painter.h>
#include <qotik/widgets/StyleRegistry.h>

using namespace qotik;

namespace
{
bool samePixels(const Image& cached, const Image& reference)
{
    for (int y = 0; y < cached.size().height(); ++y)
    {
        for (int x = 0; x < cached.size().width(); ++x)
        {
            if (cached.pixel({x, y}) != reference.pixel({x, y}))
            {
                return false;
            }
        }
    }

    return true;
}

// Revisit faces at different positions and evict a full set of colors.
// Forty large tiles also exceed the retained pixel budget, so the same
// frame must match for native bitmap replays and immediate vector draws.
bool matchesRepeatedFaces(const Style& style)
{
    Image cached(Size(800, 400));
    Image reference(cached.size());

    for (int batch : {-1, 0, 1, 2})
    {
        auto render = [&](Painter& painter, float foreground) {
            painter.save();
            painter.intersectClipRect({0, 0, 800, 399});

            for (int i = 0; i < 40; ++i)
            {
                const int key    = batch < 0 ? 0 : batch == 0 ? i : batch == 1 ? (i + 5) % 40 : i + 40;
                Palette   colors = style.palette;
                colors.panel     = Color::fromRgb(0x305078u + 0x020100u * static_cast<unsigned>(key));

                StyleOption option;
                option.palette = &colors;
                option.rect    = {0, 0, 145 + key % 5, 46 + key % 3};
                option.states.setFlag(State::Enabled);

                painter.save();
                painter.translate(float(160 * (i % 5)), float(50 * (i / 5)));
                painter.intersectClipRect(option.rect);
                style.drawPrimitive(painter, Primitive::Button, option);

                // The tile must exclude foreground and the nested clips must
                // still constrain drawing after both capture and replay.
                painter.fillRect({-1, foreground, 3, 12}, Color::Red);
                painter.restore();
            }

            painter.restore();
        };

        for (int pass = 0; pass < 6; ++pass)
        {
            Painter painter(cached);
            painter.clear(Color::White);
            render(painter, pass == 5 ? 24.f : 6.f);
        }

        // A separate clear keeps the reference painter on the vector path.
        {
            Painter painter(reference);
            painter.clear(Color::White);
        }

        {
            Painter painter(reference);
            render(painter, 24.f);
        }

        if (!samePixels(cached, reference))
        {
            return false;
        }
    }

    return true;
}

// Keep a fresh target for each vector reference so neither a brush with
// different endpoints nor an inner band can survive a previous sample.
bool matchesVector(const Style& style)
{
    Image       cached(Size(120, 80));
    const float scales[] = {1, 1.25f, 1.5f, 2};
    for (int i = 0; i < 108; ++i)
    {
        Image   reference(cached.size());
        Palette palette = style.palette;
        // Force evictions, then reuse colors across different heights.
        const int k     = i < 72 ? i : i % 4;
        palette.panel   = Color(40 + 2 * k, 220 - 2 * k, 32 + 3 * k, k % 3 ? 255 : 128);
        TextOption option;
        option.rect    = {i % 2, i % 3, 5 + i % 40, 3 + i % 21};
        option.palette = &palette;
        option.states.setFlag(State::Enabled);
        const auto draw = [&](Image& image, bool original) {
            Painter p(image);
            p.clear(i % 2 ? Color::Transparent : Color::White);
            p.fillRect(Rect(15, 0, 12, 80), Color(30, 50, 180, 170));
            p.translate(10 + i % 3 * .25f, 6);
            p.scale(scales[i % 4], scales[i % 4]);
            if (i % 7 == 0)
            {
                p.rotate(7);
            }

            if (i % 5 == 0)
            {
                p.shear(.1f, .125f);
            }

            const auto r = option.rect;
            p.intersectClipRect(i % 3 ? r : r.adjusted(1, 0, -1, 0));
            if (!original)
            {
                style.drawPrimitive(p, Primitive::Button, option);
                return;
            }

            using detail::mix;
            const auto     path  = style.outline(Primitive::Button, r);
            const auto     base  = mix(palette.panel, palette.border, 40);
            const auto     width = style.metric(Metric::BorderWidth);
            const Gradient shade = {
                {                               0,                  float(r.top())},
                {                               0,               float(r.bottom())},
                0,
                {{0, mix(base, Color::White, 82)}, {1, mix(base, Color::Black, 2)}}
            };

            p.fillPath(path, shade);
            p.strokePathInside(path, Pen(mix(base, Color::White, 30), 2 * width));
            p.strokePathInside(path, Pen(mix(palette.border, palette.text, 8), width));
        };

        draw(cached, false);
        draw(reference, true);
        if (!samePixels(cached, reference))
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
    auto        style = StyleRegistry::create("Fusion");
    Image       cached(Size(112, 50));
    Image       reference(cached.size());
    Image       stripe(Size(10, 8));
    {
        Painter p(stripe);
        p.clear(Color::Green);
    }

    for (int i = 0; i < 14; ++i)
    {
        const Color background = i == 3 ? Color::Transparent :
                                 i == 4 ? Color(50, 120, 20, 145) :
                                 i == 5 ? Color::Red :
                                          Color::White;
        Palette     palette    = style->palette;
        if (i == 6)
        {
            palette.panel = Color::Blue;
        }

        TextOption button;
        button.rect    = {0, 0, 42, 23};
        button.palette = &palette;
        button.states.setFlag(State::Enabled, true);
        button.states.setFlag(State::Hovered, i == 7);
        button.states.setFlag(State::Pressed, i == 8);
        auto render = [&](Painter& p) {
            for (int x : {4, 57})
            {
                p.save();
                p.translate(float(x), 8);
                p.intersectClipRect(button.rect);
                if (i == 1 || i == 2 || i == 9)
                {
                    p.save();
                    p.intersectClipRect({0, 0, 10, 8});
                    if (i == 1)
                    {
                        p.fillRect({0, 0, 10, 8}, Color::Blue);
                    }
                    else if (i == 2)
                    {
                        p.drawImage({0, 0, 10, 8}, stripe);
                    }
                    else
                    {
                        const Gradient g = {
                            {              0,                0},
                            {             10,                0},
                            0,
                            {{0, Color::Red}, {1, Color::Blue}}
                        };

                        p.fillPath(Shape::rectangle().outline({0, 0, 10, 8}), g);
                    }

                    p.restore();
                }

                if (i == 10)
                {
                    p.translate(0.5f, 0);
                }
                else if (i == 11)
                {
                    p.scale(1.25f, 1.25f);
                }
                else if (i == 12)
                {
                    p.clipPath(Shape::ellipse().outline(RectF(button.rect)));
                }

                style->drawPrimitive(p, Primitive::Button, button);
                p.restore();
            }
        };

        // Exercise both admission and reuse before comparing against the
        // vector renderer. Clear on each pass to reset overlap history.
        for (int pass = 0; pass < 12; ++pass)
        {
            Painter p(cached);
            p.clear(background);
            render(p);
        }

        // A fresh painter cannot assume anything about the preceding pass.
        {
            Painter p(reference);
            p.clear(background);
        }

        {
            Painter p(reference);
            render(p);
        }

        if (!samePixels(cached, reference))
        {
            return i + 1;
        }
    }

    if (!matchesVector(*style))
    {
        return 15;
    }

    return matchesRepeatedFaces(*style) ? 0 : 16;
}
