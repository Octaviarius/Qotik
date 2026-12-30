#include <qotik/core/Application.h>
#include <qotik/gui/Image.h>
#include <qotik/gui/Painter.h>
#include <qotik/gui/Window.h>

using namespace qotik;

#include <cstdio>
#include <fstream>
struct Probe : Window
{
    const Image* image   = nullptr;
    bool         painted = false;
    void         paintEvent(const PaintEvent&) override
    {
        Painter p(*this);
        p.drawImage({0, 0, 32, 32}, *image);
        painted = true;
    }
};

int main()
{
    Application         app;
    const unsigned char bmp[] = {66, 77, 58, 0, 0, 0, 0, 0, 0,  0, 54, 0, 0, 0, 40, 0, 0,   0, 1, 0,
                                 0,  0,  1,  0, 0, 0, 1, 0, 24, 0, 0,  0, 0, 0, 4,  0, 0,   0, 0, 0,
                                 0,  0,  0,  0, 0, 0, 0, 0, 0,  0, 0,  0, 0, 0, 0,  0, 255, 0};
    const char*         path  = "QotikImageTest.bmp";
    std::ofstream(path, std::ios::binary).write(reinterpret_cast<const char*>(bmp), sizeof bmp);
    Image image(path);
    if (std::remove(path) != 0 || image.size() != Size(1, 1) || image.pixel({}) != Color::Red)
    {
        return 1;
    }

    Probe w;
    w.image = &image;
    w.show();
    app.eventLoop().processEvents();
    try
    {
        Image missing(path);
        return 2;
    }
    catch (const std::system_error&)
    {
    }

    return w.painted ? 0 : 3;
}
