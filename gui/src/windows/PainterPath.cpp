#include "Contours.h"
#include "InnerStroke.h"

#include <algorithm>
#include <cmath>
#include <qotik/gui/Gradient.h>
#include <qotik/gui/PainterPath.h>

namespace qotik
{
struct PainterPath::Private
{
    enum class Kind
    {
        Move,
        Line,
        Quadratic,
        Cubic,
        Arc,
        Close
    };

    struct Command
    {
        Kind   kind;
        PointF end;
        PointF first;
        PointF second;
    };

    std::vector<Command>              commands;
    detail::ComPtr<ID2D1PathGeometry> geometry;
    PointF                            start;
    bool                              open        = false;
    bool                              hasSegments = false;

    void move(PointF position)
    {
        commands.push_back({Kind::Move, position, {}, {}});
        open  = true;
        start = position;
    }

    void append(Kind kind, PointF end, PointF first = {}, PointF second = {})
    {
        if (!open)
        {
            move(start);
        }

        commands.push_back({kind, end, first, second});
        hasSegments = true;
    }

    ID2D1PathGeometry* native()
    {
        detail::application();
        if (geometry)
        {
            return geometry.Get();
        }

        detail::ComPtr<ID2D1PathGeometry> path;
        detail::ComPtr<ID2D1GeometrySink> sink;
        detail::checkResult(detail::factory()->CreatePathGeometry(path.GetAddressOf()), "CreatePathGeometry");
        detail::checkResult(path->Open(sink.GetAddressOf()), "Open");
        sink->SetFillMode(D2D1_FILL_MODE_ALTERNATE);

        bool inFigure = false;
        for (const auto& item : commands)
        {
            const auto end = detail::point(item.end);
            switch (item.kind)
            {
                case Kind::Move:
                    if (inFigure)
                    {
                        sink->EndFigure(D2D1_FIGURE_END_OPEN);
                    }

                    sink->BeginFigure(end, D2D1_FIGURE_BEGIN_FILLED);
                    inFigure = true;
                    break;
                case Kind::Line:
                    sink->AddLine(end);
                    break;
                case Kind::Quadratic:
                    sink->AddQuadraticBezier(D2D1::QuadraticBezierSegment(detail::point(item.first), end));
                    break;
                case Kind::Cubic:
                    sink->AddBezier(D2D1::BezierSegment(detail::point(item.first), detail::point(item.second), end));
                    break;
                case Kind::Arc:
                    sink->AddArc(D2D1::ArcSegment(end,
                                                  D2D1::SizeF(item.first.x(), item.first.y()),
                                                  0,
                                                  item.second.x() > 0 ? D2D1_SWEEP_DIRECTION_COUNTER_CLOCKWISE :
                                                                        D2D1_SWEEP_DIRECTION_CLOCKWISE,
                                                  D2D1_ARC_SIZE_SMALL));
                    break;
                case Kind::Close:
                    sink->EndFigure(D2D1_FIGURE_END_CLOSED);
                    inFigure = false;
                    break;
            }
        }

        if (inFigure)
        {
            sink->EndFigure(D2D1_FIGURE_END_OPEN);
        }

        detail::checkResult(sink->Close(), "Close");
        geometry = std::move(path);
        return geometry.Get();
    }
};

PainterPath::PainterPath()
    : d(std::make_shared<Private>())
{
}

void PainterPath::detach()
{
    if (d.use_count() > 1)
    {
        d = std::make_shared<Private>(*d);
    }

    d->geometry.Reset();
}

bool PainterPath::isEmpty() const noexcept
{
    return !d->hasSegments;
}

void PainterPath::clear()
{
    d = std::make_shared<Private>();
}

void PainterPath::moveTo(PointF point)
{
    detach();
    d->move(point);
}

void PainterPath::lineTo(PointF end)
{
    detach();
    d->append(Private::Kind::Line, end);
}

void PainterPath::quadTo(PointF control, PointF end)
{
    detach();
    d->append(Private::Kind::Quadratic, end, control);
}

void PainterPath::cubicTo(PointF first, PointF second, PointF end)
{
    detach();
    d->append(Private::Kind::Cubic, end, first, second);
}

void PainterPath::arcTo(RectF bounds, float start, float sweep)
{
    if (!std::isfinite(start) || !std::isfinite(sweep))
    {
        throw std::invalid_argument("Nonfinite arc angle");
    }

    if (bounds.isEmpty() || sweep == 0)
    {
        return;
    }

    detach();
    const PointF radius(bounds.width() / 2, bounds.height() / 2);
    const auto   at = [&](float angle) {
        const double radians = angle * 3.141592653589793 / 180.0;
        return bounds.center()
             + PointF(static_cast<float>(std::cos(radians) * radius.x()),
                      static_cast<float>(-std::sin(radians) * radius.y()));
    };

    start            = std::fmod(start, 360.f);
    sweep            = (std::max)(-360.f, (std::min)(360.f, sweep));
    const auto begin = at(start);
    if (d->open)
    {
        d->append(Private::Kind::Line, begin);
    }
    else
    {
        d->move(begin);
    }

    // Native endpoints alone cannot describe a complete turn.
    const int segments = std::abs(sweep) > 180 ? 2 : 1;
    for (int i = 1; i <= segments; ++i)
    {
        const auto end = (i == segments && std::abs(sweep) == 360) ? begin : at(start + sweep * i / segments);
        d->append(Private::Kind::Arc, end, radius, {sweep, 0});
    }
}

void PainterPath::closeSubpath()
{
    if (d->open)
    {
        detach();
        d->commands.push_back({Private::Kind::Close, {}, {}, {}});
        d->open = false;
    }
}

bool PainterPath::contains(PointF point) const
{
    if (isEmpty())
    {
        return false;
    }

    BOOL inside = FALSE;
    detail::checkResult(d->native()->FillContainsPoint(detail::point(point), nullptr, &inside), "FillContainsPoint");
    return inside != FALSE;
}

RectF PainterPath::bounds() const
{
    if (isEmpty())
    {
        return {};
    }

    D2D1_RECT_F r;
    detail::checkResult(d->native()->GetBounds(nullptr, &r), "GetBounds");
    if (r.right <= r.left || r.bottom <= r.top)
    {
        return {};
    }

    return {r.left, r.top, r.right - r.left, r.bottom - r.top};
}

void Painter::clipPath(const PainterPath& path)
{
    const auto area = path.bounds();
    if (area.isEmpty())
    {
        intersectClipRect({});
        return;
    }

    detail::ComPtr<ID2D1Layer> layer;
    detail::checkResult(d->target->CreateLayer(nullptr, layer.GetAddressOf()), "CreateLayer");
    const auto mask = D2D1::LayerParameters(detail::bounds(area), path.d->native());
    d->masks.push_back(layer);
    // Each mask separates two axis clips. Rectangular intersections only
    // replace the upper clip, so earlier masks stay in target coordinates.
    d->beginDrawing();
    d->target->PushLayer(mask, layer.Get());
    d->state.masks = d->masks.size();
    d->state.clip  = d->state.clip.intersected(transform().mapRect(area));
    d->apply();
}

void Painter::drawPath(const PainterPath& path)
{
    if (!path.isEmpty())
    {
        d->drawGeometry(path.d->native());
    }
}

void Painter::fillPath(const PainterPath& path, Brush brush)
{
    if (!path.isEmpty() && brush.isEnabled())
    {
        d->target->FillGeometry(path.d->native(), d->ink(brush.color()));
    }
}

void Painter::strokePath(const PainterPath& path, Pen pen)
{
    if (!path.isEmpty() && pen.isEnabled())
    {
        d->target->DrawGeometry(path.d->native(), d->ink(pen.color()), pen.width());
    }
}

namespace detail
{
    // Retain a small working set for one-off draws. Only a request for a
    // recently evicted key justifies keeping another brush or pair of bands.
    template <class Key>
    struct CacheHistory
    {
        static constexpr std::size_t minimum = 16;
        static constexpr std::size_t maximum = 64;

        std::vector<Key> recent;
        std::size_t      next = 0;

        template <class Matches>
        bool grow(std::size_t count, Matches matches)
        {
            if (count < minimum)
            {
                return true;
            }

            if (count >= maximum)
            {
                return false;
            }

            for (const auto& old : recent)
            {
                if (matches(old))
                {
                    if (count + 1 == maximum)
                    {
                        recent.clear();
                    }

                    return true;
                }
            }

            return false;
        }

        void evict(std::size_t count, Key&& key)
        {
            if (count >= maximum)
            {
                return;
            }

            if (recent.size() < maximum - minimum)
            {
                recent.push_back(std::move(key));
                return;
            }

            recent[next] = std::move(key);
            next         = (next + 1) % recent.size();
        }
    };

    struct StrokeCache
    {
        struct Band
        {
            float                     width;
            ComPtr<ID2D1PathGeometry> geometry;
        };

        // Keep the two bands of a bevel together. The path and the native
        // contours are independent of color, destination transform and clip.
        struct Entry
        {
            PainterPath path;
            Band        first;
            Band        second;
        };

        struct Evicted
        {
            PainterPath path;
            float       first;
            float       second;
        };

        CacheHistory<Evicted> history;
        std::vector<Entry>    entries;
        std::size_t           next = 0;

        ID2D1Geometry* get(const PainterPath& path, float width)
        {
            for (auto& item : entries)
            {
                if (!PathGeometry::equal(item.path, path))
                {
                    continue;
                }

                if (item.first.width == width)
                {
                    return item.first.geometry.Get();
                }

                if (!item.second.geometry)
                {
                    item.second = {width, innerStroke(PathGeometry::get(path), width)};
                }

                if (item.second.width == width)
                {
                    return item.second.geometry.Get();
                }
            }

            Entry entry {
                path,
                {width, innerStroke(PathGeometry::get(path), width)},
                {}
            };

            if (history.grow(entries.size(), [&](const Evicted& old) {
                    return (old.first == width || old.second == width) && PathGeometry::equal(old.path, path);
                }))
            {
                entries.push_back(std::move(entry));
                return entries.back().first.geometry.Get();
            }

            auto& slot = entries[next];
            history.evict(entries.size(), {std::move(slot.path), slot.first.width, slot.second.width});
            next = (next + 1) % entries.size();
            slot = std::move(entry);
            return slot.first.geometry.Get();
        }
    };

    // Direct2D path geometry belongs to the factory. Keep one bounded cache
    // per drawing thread, including when painting a new offscreen surface.
    static thread_local StrokeCache strokes;

    void releaseStrokes() noexcept
    {
        strokes = StrokeCache();
    }
} // namespace detail

void Painter::strokePathInside(const PainterPath& path, Pen pen)
{
    if (path.isEmpty() || !pen.isEnabled())
    {
        return;
    }

    // Retain only short UI contours. Large user paths can expand into much larger bands.
    if (path.d->commands.size() <= 32)
    {
        auto* geometry = detail::strokes.get(path, pen.width());
        d->target->FillGeometry(geometry, d->ink(pen.color()));
        return;
    }

    const auto border = detail::innerStroke(path.d->native(), pen.width());
    d->target->FillGeometry(border.Get(), d->ink(pen.color()));
}

struct detail::GradientCache
{
    struct Entry
    {
        Gradient           fill;
        ComPtr<ID2D1Brush> brush;
    };

    CacheHistory<Gradient> history;
    std::vector<Entry>     entries;
    std::size_t            next = 0;

    static bool matches(const Gradient& a, const Gradient& b)
    {
        return a.radius == b.radius && (a.radius == 0 || (a.start == b.start && a.end == b.end))
            && a.stops.size() == b.stops.size()
            && std::equal(a.stops.begin(),
                          a.stops.end(),
                          b.stops.begin(),
                          [](const GradientStop& left, const GradientStop& right) {
                              return left.position == right.position && left.color == right.color;
                          });
    }

    ID2D1Brush* find(const Gradient& fill)
    {
        for (auto& entry : entries)
        {
            auto& g = entry.fill;
            if (!matches(g, fill))
            {
                continue;
            }

            // The stop collection is immutable. Direct2D allows changing
            // endpoints without rebuilding the linear brush or the collection.
            if (g.start != fill.start || g.end != fill.end)
            {
                auto* linear = static_cast<ID2D1LinearGradientBrush*>(entry.brush.Get());
                linear->SetStartPoint(point(fill.start));
                linear->SetEndPoint(point(fill.end));
                g.start = fill.start;
                g.end   = fill.end;
            }

            return entry.brush.Get();
        }

        return nullptr;
    }

    void insert(Entry entry)
    {
        if (history.grow(entries.size(), [&](const Gradient& old) { return matches(old, entry.fill); }))
        {
            entries.push_back(std::move(entry));
            return;
        }

        history.evict(entries.size(), std::move(entries[next].fill));
        entries[next] = std::move(entry);
        next          = (next + 1) % entries.size();
    }
};

void Painter::fillPath(const PainterPath& path, const Gradient& gradient)
{
    d->recordWrite();
    if (path.isEmpty())
    {
        return;
    }

    if (gradient.stops.size() < 2 || !std::isfinite(gradient.radius) || gradient.radius < 0
        || (gradient.radius == 0 && gradient.start == gradient.end))
    {
        throw std::invalid_argument("Invalid gradient");
    }

    const bool cacheable = gradient.stops.size() <= 16;
    if (cacheable && d->gradients)
    {
        if (auto* cached = d->gradients->find(gradient))
        {
            d->target->FillGeometry(path.d->native(), cached);
            return;
        }
    }

    // The usual two-stop ramp needs no temporary heap allocation.
    D2D1_GRADIENT_STOP              pair[2];
    std::vector<D2D1_GRADIENT_STOP> storage;
    auto*                           native = pair;
    if (gradient.stops.size() > 2)
    {
        storage.resize(gradient.stops.size());
        native = storage.data();
    }

    std::size_t index    = 0;
    float       previous = 0;
    for (const auto& stop : gradient.stops)
    {
        if (!(stop.position >= previous && stop.position <= 1))
        {
            throw std::invalid_argument("Invalid gradient position");
        }

        previous        = stop.position;
        native[index++] = {stop.position, D2D1::ColorF(stop.color.rgb(), stop.color.alpha() / 255.f)};
    }

    detail::ComPtr<ID2D1GradientStopCollection> stops;
    detail::checkResult(d->target->CreateGradientStopCollection(native,
                                                                static_cast<UINT32>(gradient.stops.size()),
                                                                stops.GetAddressOf()),
                        "Gradient stops");
    detail::ComPtr<ID2D1Brush> brush;

    const auto start = detail::point(gradient.start);
    if (gradient.radius > 0)
    {
        detail::ComPtr<ID2D1RadialGradientBrush> radial;
        const auto                               props = D2D1::RadialGradientBrushProperties(start,
                                                                                             D2D1::Point2F(),
                                                                                             gradient.radius,
                                                                                             gradient.radius);
        detail::checkResult(d->target->CreateRadialGradientBrush(props, stops.Get(), radial.GetAddressOf()),
                            "Radial gradient");
        brush = std::move(radial);
    }
    else
    {
        detail::ComPtr<ID2D1LinearGradientBrush> linear;
        const auto props = D2D1::LinearGradientBrushProperties(start, detail::point(gradient.end));
        detail::checkResult(d->target->CreateLinearGradientBrush(props, stops.Get(), linear.GetAddressOf()),
                            "Linear gradient");
        brush = std::move(linear);
    }

    if (cacheable)
    {
        if (!d->gradients)
        {
            d->gradients = std::make_shared<detail::GradientCache>();
        }

        d->gradients->insert({gradient, brush});
    }

    d->target->FillGeometry(path.d->native(), brush.Get());
}

ID2D1Geometry* detail::PathGeometry::get(const PainterPath& path)
{
    return path.d->native();
}

bool detail::PathGeometry::equal(const PainterPath& a, const PainterPath& b)
{
    const auto& left  = a.d->commands;
    const auto& right = b.d->commands;
    if (a.d == b.d)
    {
        return true;
    }

    if (left.size() != right.size())
    {
        return false;
    }

    for (std::size_t i = 0; i < left.size(); ++i)
    {
        const auto& x = left[i];
        const auto& y = right[i];
        if (x.kind != y.kind || x.end != y.end || x.first != y.first || x.second != y.second)
        {
            return false;
        }
    }

    return true;
}
} // namespace qotik
