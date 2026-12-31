/**
 * \file
 * \brief Two-state selection control.
 */
#pragma once

#include <qotik/core/Property.h>
#include <qotik/widgets/Pressable.h>
#include <qotik/widgets/Widgets.h>

namespace qotik
{
/** \addtogroup widgets */
/** \{ */

/** \brief A text toggle. The indicator and caption share the whole clickable area.
 * Both user activation and property writes notify toggled once per change.
 */
class CheckBox : public Pressable
{
public:
    /** \brief Creates an unchecked control. \param parent Optional owner. */
    QOTIK_WIDGETS_EXPORT explicit CheckBox(Widget* parent = nullptr);

    /** \brief Releases this control and its attached children. */
    QOTIK_WIDGETS_EXPORT ~CheckBox() override;

    Property<std::string> text;                      /**< UTF-8 caption. */
    Property<bool>        checked;                   /**< Persistent selection. */
    Signal<bool>&         toggled = checked.changed; /**< Alias for the checked property notification. */

    /** \brief Sets the caption. \param value UTF-8 text. */
    void setText(const std::string& value)
    {
        text = value;
    }

    /** \brief Returns the selection, independent of the current pointer state. */
    bool isChecked() const noexcept
    {
        return checked.value();
    }

    /** \brief Sets the selection without a click. \param value New state. */
    void setChecked(bool value)
    {
        checked = value;
    }

    /** \brief Reverses the selection even when input is disabled. */
    void toggle()
    {
        setChecked(!isChecked());
    }

    /** \brief Returns the size of the indicator and caption with spacing. */
    QOTIK_WIDGETS_EXPORT Size sizeHint() const override;

    /** \brief Returns the indicator or caption region. \param point Local position. */
    QOTIK_WIDGETS_EXPORT PartId hitTest(Point point) const override;

    /** \brief Returns the paint extent reported by the effective style. */
    Rect visualBounds() const override
    {
        return style().visualBounds(control(), styleOption());
    }

    /** \brief Installs borrowed artwork and requests layout. Reinstall after modifying variants.
     * \param icon Must outlive its use. Null removes the icon.
     * \param size Logical dimensions. \param position Placement relative to text.
     */
    void setIcon(const Icon* icon, Size size = {16, 16}, IconPosition position = IconPosition::Left)
    {
        m_icon.source   = icon;
        m_icon.size     = size;
        m_icon.position = position;
        updateGeometry();
    }

    /** \brief Returns the current artwork and placement. */
    const IconPlacement& icon() const noexcept
    {
        return m_icon;
    }

protected:
    /** \brief Returns borrowed content and the current appearance. */
    TextOption styleOption() const
    {
        TextOption option;
        initStyleOption(option);
        option.icon = m_icon;
        option.text = &text.value();

        return option;
    }

    /** \brief Returns the control variant used for layout and painting. */
    Control control() const noexcept
    {
        return indicatorType() == IndicatorType::Check ? Control::CheckBox : Control::RadioButton;
    }

    /** \brief Returns the shape used for the indicator and its focus. */
    virtual IndicatorType indicatorType() const noexcept
    {
        return IndicatorType::Check;
    }

    /** \brief Toggles before clicked is emitted. */
    void activate() override
    {
        toggle();
    }

    /** \brief Draws the indicator, caption and focus. \param painter Local painter. */
    QOTIK_WIDGETS_EXPORT void paintEvent(Painter& painter) override;

private:
    IconPlacement m_icon;
};

/** \} */
} // namespace qotik
