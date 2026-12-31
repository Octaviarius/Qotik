#pragma once
#include "Native.h"

#include <d2d1.h>
#include <memory>
#include <qotik/gui/Painter.h>
#include <vector>
#include <wrl/client.h>

struct IDWriteTextLayout;

namespace qotik
{
namespace detail
{
    using Microsoft::WRL::ComPtr;
    ID2D1Factory* factory();
    void          releaseFactory() noexcept;

    inline void checkResult(HRESULT result, const char* operation)
    {
        if (FAILED(result))
        {
            throw std::system_error(static_cast<int>(result), std::system_category(), operation);
        }
    }

    inline D2D1_RECT_F bounds(RectF rect)
    {
        return D2D1::RectF(rect.left(), rect.top(), rect.right(), rect.bottom());
    }

    inline D2D1_POINT_2F point(PointF value)
    {
        return D2D1::Point2F(value.x(), value.y());
    }

    void releaseFonts() noexcept;
    void releaseStrokes() noexcept;

    struct DrawingState
    {
        Font        font;
        Pen         pen;
        Brush       brush;
        Transform   transform;
        RectF       clip;
        std::size_t masks = 0;
        // A saved scope can add one rectangular clip below its first path mask.
        bool extraClip    = false;
    };

    struct ShadowCache;
    struct UploadCache;
    struct GradientCache;
    struct BlurBuffers;

    struct Surface
    {
        virtual Size               size() const = 0;
        virtual ID2D1RenderTarget* prepare()    = 0;

        // Only retained window targets have a future damage region.
        virtual void recordBackdrop(Rect)
        {
        }

        ComPtr<ID2D1BitmapBrush> background(RectF area, float blur);

        // Software images may finish without submitting any Direct2D commands.
        // Native windows still begin immediately to honor the paint contract.
        virtual bool writeBackground(Color) noexcept
        {
            return false;
        }

        virtual bool writeRectangle(RectF, Color) noexcept
        {
            return false;
        }

        // A later drawing command cancels any readback of the preceding image.
        virtual void captureImage() noexcept
        {
        }

        // Only an image can replay native text pixels over a known clip.
        virtual bool reuseText(PointF, IDWriteTextLayout*, Color, bool&)
        {
            return false;
        }

        bool  capture = false;
        void  beginDrawing() noexcept;
        bool  drawing         = false;
        bool  pending         = false;
        Color backgroundColor = Color::Transparent;

        void        applyTransform();
        void        apply();
        void        popMasks(std::size_t count) noexcept;
        ID2D1Brush* ink(Color color);
        void        drawGeometry(ID2D1Geometry* geometry);

        // Borrowed from the owner while a painter is active.
        ID2D1RenderTarget*              target = nullptr;
        ComPtr<ID2D1SolidColorBrush>    solid;
        DrawingState                    state;
        std::vector<DrawingState>       stack;
        std::vector<ComPtr<ID2D1Layer>> masks;
        std::shared_ptr<ShadowCache>    shadows;
        std::shared_ptr<UploadCache>    uploads;
        std::shared_ptr<GradientCache>  gradients;
        std::shared_ptr<BlurBuffers>    blurBuffers;

        // Only software images with a proven opaque background can reuse
        // flattened tiles. A saved painter state does not undo written pixels.
        bool                         softwareImage = false;
        Color                        base          = Color::Transparent;
        std::vector<RectF>           writes;
        std::shared_ptr<RasterTiles> tiles;
        void                         recordWrite() noexcept;

        Rect    damage;
        HRESULT result = S_OK;

    protected:
        ~Surface() = default;
    };
} // namespace detail
} // namespace qotik
