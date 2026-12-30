#include <qotik/gui/Rect.h>
using namespace qotik;
constexpr Rect area(Point(1, 2), Size(10, 6));
static_assert(area.center() == Point(6, 5), "center");
static_assert(!area.contains({11, 2}) && area.contains({1, 2}), "half-open");
static_assert(Point(1, 2) + PointF(.5f, 1) == PointF(1.5f, 3), "mixed arithmetic");
static_assert(!std::is_convertible<PointF, Point>::value, "explicit");
static_assert(RectF(area) * .5f == RectF(.5f, 1, 5, 3), "scale");
static_assert(area.marginsRemoved({1, 2, 3, 4}).isEmpty(), "empty");
int main()
{
    Rect r(area);
    r.translate(5, 2);
    return r.intersected(area) == Rect(6, 4, 5, 4) && r.united(area) == Rect(1, 2, 15, 8)
                && r.intersected({16, 0, 1, 8}).isEmpty() ?
               0 :
               1;
}
