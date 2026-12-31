/**
 * \file
 * \brief Single-line input.
 */
#pragma once

#include <qotik/core/Signal.h>
#include <qotik/widgets/Widget.h>
#include <qotik/widgets/Widgets.h>

namespace qotik
{
/** \addtogroup widgets */
/** \{ */

/** \brief UTF-8 editor with horizontal scrolling and code-point navigation.
 * Shift extends a selection. Ctrl+A selects all. Enter confirms and Escape cancels. */
class LineEdit : public Widget
{
public:
    /** \brief Creates an empty editor. \param parent Optional owner. */
    QOTIK_WIDGETS_EXPORT explicit LineEdit(Widget* parent = nullptr);

    /** \brief Releases this object's resources. */
    QOTIK_WIDGETS_EXPORT ~LineEdit() override;

    /** \brief Returns current UTF-8 text until the next edit. */
    const std::string& text() const noexcept
    {
        return m_text;
    }

    /** \brief Replaces all text and puts the caret at the end.
     * \param value UTF-8 text. \throws std::invalid_argument For invalid encoding or line breaks. */
    QOTIK_WIDGETS_EXPORT void setText(const std::string& value);
    /** \brief Returns the caret byte offset in the UTF-8 string. */
    std::size_t cursorPosition() const noexcept
    {
        return cursor;
    }

    /** \brief Selects all text. */
    void selectAll()
    {
        anchor = 0;
        cursor = m_text.size();
        update();
    }

    Signal<std::string> textChanged; /**< New text after editing or assignment. */
    Signal<>            accepted;    /**< Enter pressed. */
    Signal<>            canceled;    /**< Escape pressed. */
    /** \brief Returns preferred field dimensions. */
    Size sizeHint() const override
    {
        return style().sizeFromContents(Control::LineEdit, {144, 0}, styleOption());
    }

    /** \brief Tests the field. \param point Local position. */
    PartId hitTest(Point point) const override
    {
        return style().hitTest(Control::LineEdit, point, styleOption());
    }

    /** \brief Returns the paint extent reported by the effective style. */
    Rect visualBounds() const override
    {
        return style().visualBounds(Control::LineEdit, styleOption());
    }

protected:
    /** \brief Returns borrowed field content for layout and painting. */
    FieldOption styleOption() const
    {
        FieldOption option;
        initStyleOption(option);
        option.text = &m_text;
        return option;
    }

    /** \brief Paints the field, selection and caret. \param painter Local painter. */
    QOTIK_WIDGETS_EXPORT void paintEvent(Painter& painter) override;
    /** \brief Places the caret. \param event Pointer input. */
    QOTIK_WIDGETS_EXPORT void mousePressEvent(const WidgetMouseEvent& event) override;
    /** \brief Navigates and edits. \param event Key input. */
    QOTIK_WIDGETS_EXPORT void keyPressEvent(const KeyEvent& event) override;
    /** \brief Inserts committed text. \param text UTF-8 input. */
    QOTIK_WIDGETS_EXPORT void textInputEvent(const std::string& text) override;

private:
    void        replace(const std::string& text);
    std::size_t step(std::size_t from, bool forward) const;
    int         advance(std::size_t offset) const;
    std::string m_text;
    std::size_t cursor = 0, anchor = 0;
    int         scroll = 0;
};

/** \} */
} // namespace qotik
