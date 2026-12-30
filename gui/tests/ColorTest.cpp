#include <qotik/gui/Color.h>
using qotik::Color;

constexpr Color sample(0x12, 0x34, 0x56, 0x78);
static_assert(sizeof(Color) == 4, "storage");
static_assert(sample.rgba() == 0x12345678, "packing");
static_assert(sample.rgb() == 0x123456 && sample.alpha() == 0x78, "alpha");
static_assert(Color::fromRgb(sample.rgb()) == Color(0x12, 0x34, 0x56), "opaque");
static_assert(Color::fromRgba(sample.rgba()) == sample, "round trip");
static_assert(Color(Color::Transparent).alpha() == 0, "transparent");

int main()
{
    return sample.red() == 0x12 && sample.green() == 0x34 && sample.blue() == 0x56 ? 0 : 1;
}
