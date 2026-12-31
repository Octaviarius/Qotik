#include <qotik/widgets/Splitter.h>

namespace qotik
{
namespace
{
    constexpr int grip = 8;
} // namespace

Size Splitter::sizeHint() const
{
    const auto a = m_first.preferredSize(), b = m_second.preferredSize();
    return m_horizontal ? Size(a.width() + b.width() + grip, (std::max)(a.height(), b.height())) :
                          Size((std::max)(a.width(), b.width()), a.height() + b.height() + grip);
}

void Splitter::setPosition(int value)
{
    const int extent = (m_horizontal ? size().width() : size().height()) - grip;
    if (extent <= 0)
    {
        return;
    }

    const auto old = m_handle;
    m_ratio        = double((std::max)(0, (std::min)(extent, value))) / extent;
    arrange();
    if (old != m_handle)
    {
        moved(along(m_handle.topLeft()));
    }
}

void Splitter::arrange()
{
    const int  length    = (m_horizontal ? size().width() : size().height());
    const int  gap       = (std::min)(grip, length);
    const int  remaining = length - gap;
    const auto minimum   = [&](Widget& w) {
        const auto limit = w.sizePolicy().minimum;
        return m_horizontal ? limit.width() : limit.height();
    };

    const int  a = minimum(m_first), b = minimum(m_second);
    const int  position = a <= remaining - b ? (std::max)(a, (std::min)(remaining - b, int(remaining * m_ratio + .5))) :
                                               int(remaining * double(a) / (double(a) + b));
    const auto slice    = [&](int start, int sizeAlong) {
        return m_horizontal ? Rect(start, 0, sizeAlong, size().height()) : Rect(0, start, size().width(), sizeAlong);
    };

    m_handle = slice(position, gap);
    m_first.setGeometry(slice(0, position));
    m_second.setGeometry(slice(position + gap, remaining - position));
    update();
}

void Splitter::paintEvent(Painter& p)
{
    StyleOption o;
    initStyleOption(o);
    o.rect = m_handle;
    style().drawPrimitive(p, Primitive::Separator, o);
}

Splitter::Splitter(Widget* parent, Orientation axis)
    : Widget(parent)
    , m_horizontal(axis == Orientation::Horizontal)
{
    setFocusable(true);
}

Splitter::~Splitter() = default;
} // namespace qotik
