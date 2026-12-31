/**
 * \file
 * \brief Draggable integer slider.
 */
#pragma once

#include <qotik/widgets/RangeWidget.h>
#include <qotik/widgets/Widgets.h>

namespace qotik
{
/** \addtogroup widgets */
/** \{ */

/** \brief Bounded slider increasing rightward or downward. Supports arrow keys and Home/End. */
class Slider : public RangeWidget
{
public:
    /** \brief Identifies the track and draggable thumb. */
    enum Region : PartId
    {
        Track  = StylePart::Track, /**< Track. */
        Handle = StylePart::Handle /**< Thumb. */
    };

    /** \brief Creates a focusable slider. \param parent Owner. \param direction Movement axis. */
    QOTIK_WIDGETS_EXPORT explicit Slider(Widget* parent = nullptr, Orientation direction = Orientation::Horizontal);

    /** \brief Releases this object's resources. */
    QOTIK_WIDGETS_EXPORT ~Slider() override;

    /** \brief Returns the movement axis. */
    Orientation orientation() const noexcept
    {
        return m_direction;
    }

    /** \brief Returns the local thumb rectangle. */
    QOTIK_WIDGETS_EXPORT Rect handleRect() const;
    /** \brief Returns the thumb or track. \param point Local position. */
    QOTIK_WIDGETS_EXPORT PartId hitTest(Point point) const override;
    /** \brief Returns preferred dimensions. */
    QOTIK_WIDGETS_EXPORT Size sizeHint() const override;

    /** \brief Returns the paint extent reported by the effective style. */
    Rect visualBounds() const override
    {
        return style().visualBounds(control(), styleOption());
    }

protected:
    /** \brief Returns the style control ID. */
    virtual Control control() const noexcept
    {
        return Control::Slider;
    }

    /** \brief Returns value and movement parameters. */
    virtual SliderOption styleOption() const
    {
        auto option        = rangeOption();
        option.orientation = m_direction;
        return option;
    }

    /** \brief Draws the track and thumb. \param painter Local painter. */
    QOTIK_WIDGETS_EXPORT void paintEvent(Painter& painter) override;
    /** \brief Starts dragging. \param event Pointer input. */
    QOTIK_WIDGETS_EXPORT void mousePressEvent(const WidgetMouseEvent& event) override;
    /** \brief Tracks the pointer. \param event Pointer input. */
    QOTIK_WIDGETS_EXPORT void mouseMoveEvent(const WidgetMouseEvent& event) override;
    /** \brief Ends dragging. \param event Pointer input. */
    QOTIK_WIDGETS_EXPORT void mouseReleaseEvent(const WidgetMouseEvent& event) override;
    /** \brief Cancels the active gesture. */
    void mouseCancelEvent() override
    {
        setState(State::Pressed, false);
    }

    /** \brief Moves by keyboard. \param event Key input. */
    QOTIK_WIDGETS_EXPORT void keyPressEvent(const KeyEvent& event) override;
    /** \brief Returns the usable axis length. */
    int length() const noexcept
    {
        return m_direction == Orientation::Horizontal ? size().width() : size().height();
    }

private:
    int handleLength() const
    {
        const auto r = handleRect();
        return orientation() == Orientation::Horizontal ? r.width() : r.height();
    }

    int axis(Point p) const
    {
        return m_direction == Orientation::Horizontal ? p.x() : p.y();
    }

    Orientation m_direction;
    int         m_offset = 0;
};

/** \} */
} // namespace qotik
