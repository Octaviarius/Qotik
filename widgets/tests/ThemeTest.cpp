#include <algorithm>
#include <qotik/core/Application.h>
#include <qotik/gui/Painter.h>
#include <qotik/widgets/StyleRegistry.h>

using namespace qotik;

int main()
{
    Application                        app;
    std::vector<std::vector<unsigned>> fingerprints;
    for (const auto& name : StyleRegistry::names())
    {
        auto         style = StyleRegistry::create(name);
        Image        image(Size(144, 72));
        ButtonOption button;
        button.rect       = {16, 16, 112, 40};
        button.states     = State::Enabled;
        const auto bounds = style->visualBounds(Control::Button, button);
        {
            Painter p(image);
            p.clear(Color::Transparent);
            style->drawControl(p, Control::Button, button);
        }

        if (!image.pixel({72, 36}).alpha())
        {
            return 1;
        }

        std::vector<unsigned> pixels;
        for (int y = 0; y < 72; ++y)
        {
            for (int x = 0; x < 144; ++x)
            {
                auto c = image.pixel({x, y});
                if (c.alpha() && !bounds.contains({x, y}))
                {
                    return 2;
                }

                pixels.push_back(c.rgba());
            }
        }

        if (std::find(fingerprints.begin(), fingerprints.end(), pixels) != fingerprints.end())
        {
            return 3;
        }

        fingerprints.push_back(std::move(pixels));
        if (name == "Neumorphism" || name == "Glassmorphism")
        {
            button.states.setFlag(State::Pressed, true);
            if (bounds == button.rect || style->visualBounds(Control::Button, button) != button.rect)
            {
                return 4;
            }

            const auto before = image.pixel({72, 19});
            {
                Painter p(image);
                p.clear(Color::Transparent);
                style->drawControl(p, Control::Button, button);
            }

            if (image.pixel({72, 19}) == before || image.pixel({72, 57}).alpha())
            {
                return 5;
            }
        }
    }
}
