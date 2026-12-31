#include <qotik/core/Application.h>
#include <qotik/gui/Gradient.h>
#include <qotik/gui/Painter.h>
#include <qotik/widgets/StyleRegistry.h>

using namespace qotik;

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

        for (int y = 0; y < cached.size().height(); ++y)
        {
            for (int x = 0; x < cached.size().width(); ++x)
            {
                if (cached.pixel({x, y}) != reference.pixel({x, y}))
                {
                    return i + 1;
                }
            }
        }
    }

    return 0;
}
