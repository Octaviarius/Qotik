#pragma once
#include "Native.h"

#include <d2d1.h>
#include <qotik/gui/Painter.h>
#include <vector>
#include <wrl/client.h>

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

    struct DrawingState
    {
        Font   font;
        Pen    pen;
        Brush  brush;
        PointF origin;
        RectF  clip;
    };

    struct Surface
    {
        void        prepare(HWND window, Size size);
        void        apply();
        ID2D1Brush* ink(Color color);
        void        checkFrame(HWND window);

        void drawGeometry(ID2D1Geometry* geometry);

        ComPtr<ID2D1HwndRenderTarget> target;
        ComPtr<ID2D1SolidColorBrush>  solid;
        DrawingState                  state;
        std::vector<DrawingState>     stack;
        Rect                          damage;
        HRESULT                       result = S_OK;
        bool                          active = false;
    };
} // namespace detail
} // namespace qotik
