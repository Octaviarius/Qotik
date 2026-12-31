#include <qotik/core/Application.h>
#include <qotik/widgets/Separator.h>

using namespace qotik;

int main()
{
    Application app;
    Separator   h, v(nullptr, Orientation::Vertical);
    return h.sizePolicy().vertical == Policy::Fixed && v.sizePolicy().horizontal == Policy::Fixed
                && h.hitTest({}) == Widget::None ?
               0 :
               1;
}
