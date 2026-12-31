#include <qotik/core/Application.h>
#include <qotik/widgets/CommonStyle.h>
#include <qotik/widgets/Frame.h>

using namespace qotik;

#include <qotik/gui/Image.h>
#include <qotik/gui/Painter.h>
struct Probe : Frame
{
    using Frame::paintEvent;
};

int main()
{
    Application app;
    Image       image(Size(40, 40));
    Probe       f;
    f.resize(image.size());
    CommonStyle s;
    s.metrics.radius = 0;
    f.setStyle(&s);
    {
        Painter p(image);
        f.paintEvent(p);
    }

    if (image.pixel({0, 0}) != s.palette.border || image.pixel({10, 10}) != s.palette.panel)
    {
        return 1;
    }

    f.bordered = false;
    {
        Painter p(image);
        f.paintEvent(p);
    }

    return image.pixel({0, 0}) == s.palette.panel ? 0 : 2;
}
