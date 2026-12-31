/**
 * \file
 * \brief Multiline document editing.
 */
#pragma once

#include <qotik/gui/TextLayout.h>
#include <qotik/widgets/LineEdit.h>
#include <qotik/widgets/ScrollBar.h>
#include <qotik/widgets/Widgets.h>

namespace qotik
{
/** \addtogroup widgets */
/** \{ */

/** \brief Edits wrapped paragraphs on the GUI thread using a multiline TextModel.
 * Enter inserts a line break. Ctrl+Enter submits the document. Password mode and input masks
 * require a single line and throw std::invalid_argument when enabled here. */
class TextEdit : public LineEdit
{
public:
    /** \brief Creates an empty editor. \param parent Optional owner. */
    QOTIK_WIDGETS_EXPORT explicit TextEdit(Widget* parent = nullptr);
    /** \brief Releases the cached layout and scroll bar. */
    QOTIK_WIDGETS_EXPORT ~TextEdit() override;
    /** \brief Returns the preferred area for several lines. */
    QOTIK_WIDGETS_EXPORT Size sizeHint() const override;
    /** \brief Returns the owned scroll bar. */
    ScrollBar& verticalBar() noexcept
    {
        return bar;
    }

protected:
    /** \brief Draws the field, selection and insertion point. \param painter Local painter. */
    QOTIK_WIDGETS_EXPORT void paintEvent(Painter& painter) override;
    /** \brief Handles vertical movement and line breaks. \param event Key input. */
    QOTIK_WIDGETS_EXPORT void keyPressEvent(const KeyEvent& event) override;
    /** \brief Rewraps the document. \param event New extent. */
    void resizeEvent(const ResizeEvent& event) override
    {
        (void)event;
        reflow();
    }

    /** \brief Recomputes line and scroll metrics. */
    void styleChangeEvent() override
    {
        reflow();
    }

    /** \brief Reflows the changed document before notifying external observers. */
    void textChangeEvent() override
    {
        reflow();
    }

    /** \brief Scrolls vertically. \param event Wheel rotation. */
    void wheelEvent(const WidgetMouseEvent& event) override
    {
        bar.scroll(event.wheelDelta);
    }

    /** \brief Maps a pointer into wrapped text. \param point Local pixel. */
    QOTIK_WIDGETS_EXPORT std::size_t positionAt(Point point) const override;
    /** \brief Returns the visible composition anchor. */
    QOTIK_WIDGETS_EXPORT Rect inputMethodRect() const override;
    /** \brief Keeps the caret in the viewport. */
    QOTIK_WIDGETS_EXPORT void cursorChangeEvent() override;

private:
    struct Document;

    QOTIK_WIDGETS_EXPORT void reflow();
    ScrollBar                 bar {this};
    Rect                      viewport;
    std::unique_ptr<Document> paragraph;
    std::unique_ptr<Document> previous;
    float                     preferredX = -1;
};

/** \} */
} // namespace qotik
