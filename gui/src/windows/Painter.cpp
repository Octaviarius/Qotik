#include "Surface.h"

#include <algorithm>
#include <cmath>
#include <qotik/gui/PainterPath.h>

namespace qotik
{
namespace detail
{
    namespace
    {
        thread_local ComPtr<ID2D1Factory> drawingFactory;

        D2D1_COLOR_F nativeColor(Color c)
        {
            return D2D1::ColorF(c.rgb(), c.alpha() / 255.0f);
        }
    } // namespace

    ID2D1Factory* factory()
    {
        application();
        if (!drawingFactory)
        {
            checkResult(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, drawingFactory.GetAddressOf()),
                        "D2D1CreateFactory");
        }

        return drawingFactory.Get();
    }

    void releaseFactory() noexcept
    {
        releaseStrokes();
        drawingFactory.Reset();
    }

    void Surface::beginDrawing() noexcept
    {
        if (drawing)
        {
            return;
        }

        target->BeginDraw();
        drawing = true;
        if (pending)
        {
            target->Clear(nativeColor(backgroundColor));
            pending = false;
        }

        apply();
    }

    void Surface::applyTransform()
    {
        if (!drawing)
        {
            return;
        }

        const auto& t = state.transform;
        target->SetTransform(D2D1::Matrix3x2F(t.a, t.b, t.c, t.d, t.x, t.y));
    }

    void Surface::apply()
    {
        target->SetTransform(D2D1::Matrix3x2F::Identity());
        target->PushAxisAlignedClip(bounds(state.clip), D2D1_ANTIALIAS_MODE_ALIASED);
        applyTransform();
    }

    void Surface::recordWrite() noexcept
    {
        capture = false;
        beginDrawing();
        if (!base.alpha() || (!writes.empty() && writes.back().intersected(state.clip) == state.clip))
        {
            return;
        }

        // Conservatively exclude the current native axis clip. The queried
        // tile is pixel-aligned, so even a fractional intersection blocks reuse.
        if (state.masks || state.clip == RectF(damage) || writes.size() == 64 || !writes.capacity())
        {
            base = Color::Transparent;
            return;
        }

        writes.push_back(state.clip);
    }

    ID2D1Brush* Surface::ink(Color color)
    {
        recordWrite();
        solid->SetColor(nativeColor(color));
        return solid.Get();
    }
} // namespace detail

Painter::Painter(PaintTarget target)
    : d(target.d)
{
    if (!isGuiThread() || d->target)
    {
        throw std::logic_error("Painter requires exclusive access on the GUI thread");
    }

    auto* native = d->prepare();
    if (!d->solid)
    {
        detail::checkResult(native->CreateSolidColorBrush(detail::nativeColor(Color::Black), d->solid.GetAddressOf()),
                            "CreateSolidColorBrush");
    }

    d->base = Color::Transparent;
    d->writes.clear();
    d->state      = detail::DrawingState();
    d->target     = native;
    d->state.clip = RectF(d->damage);
    if (!d->softwareImage)
    {
        d->beginDrawing();
    }
}

void detail::Surface::popMasks(std::size_t count) noexcept
{
    while (masks.size() > count)
    {
        target->PopAxisAlignedClip();
        target->PopLayer();
        masks.pop_back();
    }
}

Painter::~Painter() noexcept
{
    while (!d->stack.empty())
    {
        restore();
    }

    if (d->pending)
    {
        if (!d->writeBackground(d->backgroundColor))
        {
            d->beginDrawing();
        }

        d->pending = false;
    }

    if (d->drawing)
    {
        d->popMasks(0);
        d->target->PopAxisAlignedClip();
        d->result  = d->target->EndDraw();
        d->drawing = false;
    }

    if (d->capture)
    {
        if (SUCCEEDED(d->result))
        {
            d->captureImage();
        }

        d->capture = false;
    }

    d->target = nullptr;
}

void Painter::clear(Color color)
{
    d->capture = false;
    if (!d->drawing && d->state.clip == RectF(d->damage) && (color.alpha() == 255 || color == Color::Transparent))
    {
        d->pending         = true;
        d->backgroundColor = color;
    }
    else
    {
        d->beginDrawing();
        d->target->Clear(detail::nativeColor(color));
    }

    if (d->softwareImage && !d->state.masks && d->state.clip == RectF(d->damage))
    {
        d->base = color.alpha() == 255 ? color : Color::Transparent;
        d->writes.clear();
    }
    else
    {
        d->recordWrite();
    }
}

void Painter::save()
{
    d->stack.push_back(d->state);
    d->state.extraClip = false;
}

void Painter::restore()
{
    if (d->stack.empty())
    {
        throw std::logic_error("No saved painter state");
    }

    const auto& old     = d->state.transform;
    const auto& saved   = d->stack.back().transform;
    const bool  changed = old.x != saved.x || old.y != saved.y || old.a != saved.a || old.b != saved.b
                       || old.c != saved.c || old.d != saved.d;
    d->popMasks(d->stack.back().masks);
    if (d->state.extraClip)
    {
        d->target->PopAxisAlignedClip();
    }

    d->state = std::move(d->stack.back());
    d->stack.pop_back();
    if (changed)
    {
        d->applyTransform();
    }
}

void Painter::setPen(Pen pen)
{
    d->state.pen = pen;
}

Pen Painter::pen() const
{
    return d->state.pen;
}

void Painter::setBrush(Brush brush)
{
    d->state.brush = brush;
}

Brush Painter::brush() const
{
    return d->state.brush;
}

Transform Painter::transform() const
{
    return d->state.transform;
}

void Painter::setTransform(Transform value)
{
    value.inverted();
    d->state.transform = value;
    d->applyTransform();
}

void Painter::translate(float x, float y)
{
    d->state.transform.translate(x, y);
    d->applyTransform();
}

PointF Painter::origin() const
{
    return transform().map({});
}

void Painter::intersectClipRect(RectF area)
{
    const auto clip = d->state.clip.intersected(transform().mapRect(area));
    if (clip == d->state.clip)
    {
        return;
    }

    // A top-level integer clip cannot be restored to a wider area. Defer the
    // native clip until a drawing operation actually needs Direct2D.
    if (!d->drawing && d->stack.empty() && !clip.isEmpty() && clip.left() == std::floor(clip.left())
        && clip.top() == std::floor(clip.top()) && clip.right() == std::floor(clip.right())
        && clip.bottom() == std::floor(clip.bottom()))
    {
        d->state.clip = clip;
        return;
    }

    d->beginDrawing();
    // Keep the parent's clip in place for restore(). A path mask already owns
    // a replaceable top clip, as does a previous intersection in this scope.
    if (!d->stack.empty() && !d->state.extraClip && d->state.masks == d->stack.back().masks)
    {
        d->state.extraClip = true;
    }
    else
    {
        d->target->PopAxisAlignedClip();
    }

    d->state.clip = clip;
    d->apply();
}

RectF Painter::clipRect() const
{
    return transform().inverted().mapRect(d->state.clip);
}

void Painter::fillRect(RectF rect, Color color)
{
    if (!rect.isEmpty())
    {
        const auto& t = d->state.transform;
        if (d->softwareImage && color.alpha() == 255 && !d->state.masks && d->state.clip == RectF(d->damage)
            && rect == d->state.clip && t.a == 1 && t.d == 1 && t.b == 0 && t.c == 0 && t.x == 0 && t.y == 0)
        {
            if (!d->drawing)
            {
                d->pending         = true;
                d->backgroundColor = color;
            }
            else
            {
                d->target->FillRectangle(detail::bounds(rect), d->ink(color));
            }

            d->base = color;
            d->writes.clear();
            return;
        }

        // Before a native command, an aligned opaque fill needs
        // no sampling, blending, or path antialiasing.
        if (!d->drawing && color.alpha() == 255 && t.a == 1 && t.d == 1 && t.b == 0 && t.c == 0
            && d->writeRectangle(rect, color))
        {
            d->pending = false;
            d->base    = Color::Transparent;
            return;
        }

        d->target->FillRectangle(detail::bounds(rect), d->ink(color));
    }
}

std::shared_ptr<detail::RasterTiles>* Painter::rasterTiles(Rect area, Color& background) const
{
    const auto& t = d->state.transform;
    if (!d->base.alpha() || d->state.masks || t.a != 1 || t.b != 0 || t.c != 0 || t.d != 1 || !std::isfinite(t.x)
        || !std::isfinite(t.y) || std::floor(t.x) != t.x || std::floor(t.y) != t.y)
    {
        return nullptr;
    }

    const RectF box(t.x, t.y, float(area.width()), float(area.height()));
    if (d->state.clip != box)
    {
        return nullptr;
    }

    for (const auto& clip : d->writes)
    {
        if (!box.intersected(clip).isEmpty())
        {
            return nullptr;
        }
    }

    if (d->writes.capacity() == 0)
    {
        d->writes.reserve(64);
    }

    background = d->base;
    return &d->tiles;
}

struct Painter::RasterTile
{
    detail::ComPtr<ID2D1Bitmap> bitmap;
};

std::shared_ptr<Painter::RasterTile> Painter::captureTile()
{
    // rasterTiles() has verified a full, integer clip without layers. Copy
    // the actual pixels since even a whole-pixel move can round a gradient
    // differently. The tile belongs to this render target alone.
    const auto area       = d->state.clip;
    const auto size       = D2D1::SizeU(UINT(area.width()), UINT(area.height()));
    const auto source     = D2D1::RectU(UINT(area.left()), UINT(area.top()), UINT(area.right()), UINT(area.bottom()));
    const auto properties = D2D1::BitmapProperties(d->target->GetPixelFormat());
    auto       tile       = std::make_shared<RasterTile>();

    if (FAILED(d->target->CreateBitmap(size, properties, tile->bitmap.GetAddressOf())))
    {
        return {};
    }

    // Direct2D requires an unclipped source. The first state owns the base
    // clip. Each nested scope may own one more, stored in device coordinates.
    const auto clips = [&](bool restore) {
        for (std::size_t i = 0; i <= d->stack.size(); ++i)
        {
            const auto& state = i == d->stack.size() ? d->state : d->stack[i];
            if (i && !state.extraClip)
            {
                continue;
            }

            if (restore)
            {
                d->target->PushAxisAlignedClip(detail::bounds(state.clip), D2D1_ANTIALIAS_MODE_ALIASED);
            }
            else
            {
                d->target->PopAxisAlignedClip();
            }
        }
    };

    clips(false);
    const auto result = tile->bitmap->CopyFromRenderTarget(nullptr, d->target, &source);
    d->target->SetTransform(D2D1::Matrix3x2F::Identity());
    clips(true);
    d->applyTransform();
    return SUCCEEDED(result) ? tile : nullptr;
}

void Painter::drawTile(RectF destination, const RasterTile& tile)
{
    d->recordWrite();
    d->target->DrawBitmap(tile.bitmap.Get(), detail::bounds(destination));
}

void Painter::drawLine(PointF from, PointF to)
{
    if (pen().isEnabled())
    {
        // The grid may send both separators even when the clip covers only
        // the cell interior. Leave room for the entire antialiased stroke.
        const auto& t = d->state.transform;
        if ((!d->drawing || d->capture) && t.a == 1 && t.b == 0 && t.c == 0 && t.d == 1)
        {
            const auto& clip = d->state.clip;
            const float pad  = pen().width() / 2 + 1;
            const auto  a    = t.map(from);
            if ((from.y() == to.y() && (a.y() + pad < clip.top() || a.y() - pad > clip.bottom()))
                || (from.x() == to.x() && (a.x() + pad < clip.left() || a.x() - pad > clip.right())))
            {
                return;
            }
        }

        d->target->DrawLine(detail::point(from), detail::point(to), d->ink(pen().color()), pen().width());
    }
}

void detail::Surface::drawGeometry(ID2D1Geometry* geometry)
{
    if (state.brush.isEnabled())
    {
        target->FillGeometry(geometry, ink(state.brush.color()));
    }

    if (state.pen.isEnabled())
    {
        target->DrawGeometry(geometry, ink(state.pen.color()), state.pen.width());
    }
}

void Painter::drawPolygon(const std::vector<PointF>& points)
{
    if (points.size() < 3)
    {
        return;
    }

    PainterPath path;
    path.moveTo(points.front());
    for (std::size_t i = 1; i < points.size(); ++i)
    {
        path.lineTo(points[i]);
    }

    path.closeSubpath();
    drawPath(path);
}

void Painter::drawRect(RectF rect)
{
    if (rect.isEmpty())
    {
        return;
    }

    const auto shape = detail::bounds(rect);
    if (brush().isEnabled())
    {
        d->target->FillRectangle(shape, d->ink(brush().color()));
    }

    if (pen().isEnabled())
    {
        d->target->DrawRectangle(shape, d->ink(pen().color()), pen().width());
    }
}

void Painter::drawRoundedRect(RectF rect, float radius)
{
    if (rect.isEmpty())
    {
        return;
    }

    const float r     = (std::max)(0.f, (std::min)(radius, (std::min)(rect.width(), rect.height()) / 2));
    const auto  shape = D2D1::RoundedRect(detail::bounds(rect), r, r);
    if (brush().isEnabled())
    {
        d->target->FillRoundedRectangle(shape, d->ink(brush().color()));
    }

    if (pen().isEnabled())
    {
        d->target->DrawRoundedRectangle(shape, d->ink(pen().color()), pen().width());
    }
}

void Painter::drawEllipse(RectF rect)
{
    if (rect.isEmpty())
    {
        return;
    }

    const auto shape = D2D1::Ellipse(detail::point(rect.center()), rect.width() / 2, rect.height() / 2);
    if (brush().isEnabled())
    {
        d->target->FillEllipse(shape, d->ink(brush().color()));
    }

    if (pen().isEnabled())
    {
        d->target->DrawEllipse(shape, d->ink(pen().color()), pen().width());
    }
}

} // namespace qotik
