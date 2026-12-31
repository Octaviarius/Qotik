/**
 * \file
 * \brief Single-line input.
 */
#pragma once
#include <functional>
#include <memory>
#include <qotik/core/Signal.h>
#include <qotik/widgets/TextModel.h>
#include <qotik/widgets/Widget.h>
#include <qotik/widgets/Widgets.h>
#include <vector>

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
        return source->text();
    }

    /** \brief Replaces all text and puts the caret at the end.
     * \param value UTF-8 text. \throws std::invalid_argument For invalid encoding or line breaks. */
    QOTIK_WIDGETS_EXPORT void setText(const std::string& value);
    /** \brief Returns the caret byte offset in the UTF-8 string. */
    std::size_t cursorPosition() const noexcept
    {
        return cursor.position();
    }

    /** \brief Selects the whole document. */
    void selectAll()
    {
        setSelection(0, text().size());
    }

    /** \brief Returns both ends of this view's selection. */
    TextCursor textCursor() const noexcept
    {
        return cursor;
    }

    /** \brief Selects a range, preserving direction. \param anchor Fixed byte. \param position Moving byte.
     * \throws std::out_of_range For invalid boundaries. */
    void setSelection(std::size_t anchor, std::size_t position)
    {
        cursor.select(text(), anchor, position);
        cursorChangeEvent();
        update();
    }

    /** \brief Returns the selected UTF-8 bytes. */
    std::string selectedText() const
    {
        return text().substr(cursor.start(), cursor.end() - cursor.start());
    }

    /** \brief Returns shared ownership of the current document. */
    std::shared_ptr<TextModel> model() const
    {
        return source;
    }

    /** \brief Observes an existing document, resetting this view's cursor.
     * \param model Shared document or null for a fresh local one.
     * \throws std::invalid_argument For an incompatible line mode. */
    QOTIK_WIDGETS_EXPORT void setModel(std::shared_ptr<TextModel> model);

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

    /** \brief Publishes the selection. \return False for an empty selection or unavailable clipboard. */
    QOTIK_WIDGETS_EXPORT bool copy() const;
    /** \brief Removes the selection only after a successful copy. \return Whether text was cut. */
    QOTIK_WIDGETS_EXPORT bool cut();
    /** \brief Replaces the selection with Unicode clipboard text, folding line breaks in single-line fields.
     * \return Whether a nonempty clipboard value was available for insertion. */
    QOTIK_WIDGETS_EXPORT bool paste();

    /** \brief Returns the hint shown for an empty document. */
    const std::string& placeholderText() const noexcept
    {
        return hint;
    }

    /** \brief Changes the empty field hint. \param value Single line of UTF-8. */
    void setPlaceholderText(const std::string& value)
    {
        if (value.find_first_of("\r\n") != std::string::npos)
        {
            throw std::invalid_argument("Multiline hint");
        }

        style().textSize(value);
        hint = value;
        update();
    }

    /** \brief Returns whether user edits are blocked. */
    bool isReadOnly() const noexcept
    {
        return readOnly;
    }

    /** \brief Allows selection and copying while blocking user edits. \param on Read-only mode. */
    void setReadOnly(bool on)
    {
        readOnly = on;
        update();
    }

    /** \brief Returns whether characters are obscured. */
    bool isPassword() const noexcept
    {
        return password;
    }

    /** \brief Masks display and disables copying and cutting. The model still stores plain text.
     * \param on Password mode. */
    void setPassword(bool on)
    {
        if (multiline && on)
        {
            throw std::invalid_argument("Password requires a single line");
        }

        password = on;
        scroll   = 0;
        update();
    }

    /** \brief Returns the visible text excluding the placeholder. */
    QOTIK_WIDGETS_EXPORT std::string displayText() const;
    /** \brief Returns the shared document length limit. */
    std::size_t maxLength() const noexcept
    {
        return source->maxLength();
    }

    /** \brief Sets the limit on all views of this document. \param count Maximum number of code points. */
    void setMaxLength(std::size_t count)
    {
        auto model = source;
        model->setMaxLength(count);
    }

    /** \brief Changes the check performed on confirmation, allowing intermediate edits.
     * \param check Owned predicate on UTF-8 text or empty to accept every value. */
    void setValidator(std::function<bool(const std::string&)> check)
    {
        validator = std::move(check);
    }

    /** \brief Returns whether the current value can be submitted. */
    bool hasAcceptableInput() const
    {
        return (mask.empty() || (text().size() == slots.size() && fits(text()))) && (!validator || validator(text()));
    }

    /** \brief Emits accepted for valid input and inputRejected otherwise. */
    void submit()
    {
        if (hasAcceptableInput())
        {
            accepted();
        }
        else
        {
            inputRejected();
        }
    }

    Signal<> inputRejected; /**< A submission failed the current validation rule. */

    /** \brief Sets an ASCII mask. Use 0 for digits, A for letters, X for either and punctuation for literals.
     * User input accepts raw or formatted text. The model stores raw characters. Programmatic assignments
     * that do not fit remain visible and cannot be submitted. Password display takes precedence.
     * \param pattern Mask such as AA-000 or empty to disable it.
     * \throws std::invalid_argument For unsupported patterns. */
    QOTIK_WIDGETS_EXPORT void setInputMask(const std::string& pattern);
    /** \brief Returns the mask including literal separators. */
    const std::string& inputMask() const noexcept
    {
        return mask;
    }

protected:
    /** \brief Initializes a specialized editor. \param parent Optional owner. \param multiline Enable paragraphs. */
    QOTIK_WIDGETS_EXPORT LineEdit(Widget* parent, bool multiline);
    /** \brief Updates internal document state before external text change notifications. */
    virtual void textChangeEvent()
    {
    }

    /** \brief Called after navigation so that a derived editor can reveal the insertion point. */
    virtual void cursorChangeEvent()
    {
    }

    /** \brief Returns the visible caret for native composition, or an empty rectangle for read-only input. */
    QOTIK_WIDGETS_EXPORT Rect inputMethodRect() const override;
    /** \brief Returns borrowed field content for layout and painting. */
    FieldOption styleOption() const
    {
        FieldOption option;
        initStyleOption(option);
        option.rect = editorRect();
        option.text = &text();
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

    /** \brief Extends a captured selection. \param event Pointer input. */
    QOTIK_WIDGETS_EXPORT void mouseMoveEvent(const WidgetMouseEvent& event) override;
    /** \brief Ends a drag. \param event Pointer input. */
    void mouseReleaseEvent(const WidgetMouseEvent& event) override
    {
        if (event.button == MouseButton::Left)
        {
            dragging = false;
        }
    }

    /** \brief Stops selection on capture loss. */
    void mouseCancelEvent() override
    {
        dragging = false;
    }

    /** \brief Maps local input to a UTF-8 byte position. \param point Local pixel. */
    QOTIK_WIDGETS_EXPORT virtual std::size_t positionAt(Point point) const;

    /** \brief Returns the local field bounds for painting, hit testing and the input method.
     * Specialized editors can reserve space for adjacent controls by shrinking this rectangle. */
    virtual Rect editorRect() const
    {
        return rect();
    }

private:
    const bool                              multiline;
    std::size_t                             displayOffset(std::size_t pos) const;
    std::string                             mask;
    std::vector<std::size_t>                slots;
    QOTIK_WIDGETS_EXPORT bool               fits(const std::string& value) const;
    std::function<bool(const std::string&)> validator;
    std::string                             hint;
    bool                                    readOnly = false, password = false;
    void                                    replace(const std::string& value);
    std::shared_ptr<TextModel>              source;
    Connection                              connection;
    TextCursor                              cursor;
    int                                     scroll   = 0;
    bool                                    dragging = false;
};

/** \} */
} // namespace qotik
