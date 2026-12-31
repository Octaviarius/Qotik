/**
 * \file
 * \brief Drop-down single selection.
 */
#pragma once

#include <memory>
#include <qotik/core/ScopedConnection.h>
#include <qotik/core/Signal.h>
#include <qotik/widgets/ItemModel.h>
#include <qotik/widgets/Widget.h>
#include <qotik/widgets/Widgets.h>

namespace qotik
{
/** \addtogroup widgets */
/** \{ */

/** \brief GUI-thread selector displaying column zero of the model's root rows.
 * Use arrows to navigate, Enter or Space to confirm and Escape to dismiss.
 * Each box keeps its own selection. Attaching or resetting the model selects
 * its first row if available. Appending to an empty model selects its first
 * row. Later appends preserve the selection, including an explicit -1. */
class ComboBox : public Widget
{
public:
    /** \brief Creates a selector with a private empty StringModel. \param parent Optional owner. */
    QOTIK_WIDGETS_EXPORT explicit ComboBox(Widget* parent = nullptr);
    /** \brief Removes an open popup. */
    QOTIK_WIDGETS_EXPORT ~ComboBox() override;
    /** \brief Returns the non-null borrowed model until replacement or destruction. */
    ItemModel* model() const noexcept
    {
        return source.get();
    }

    /** \brief Returns a shared reference to the model for use by other controls. */
    std::shared_ptr<ItemModel> sharedModel() const noexcept
    {
        return source;
    }

    /** \brief Changes the source and dismisses an open popup. Reassigning the same source has no effect.
     * \param model Shared source or null for a fresh empty StringModel. */
    QOTIK_WIDGETS_EXPORT void setModel(std::shared_ptr<ItemModel> model);

    /** \brief Replaces the source with a new private model, leaving any shared data unchanged.
     * \param items UTF-8 labels. Selects the first entry if available. */
    QOTIK_WIDGETS_EXPORT void setItems(std::vector<std::string> items);
    /** \brief Returns selected row or -1. */
    int currentIndex() const noexcept
    {
        return current;
    }

    /** \brief Returns the selected text, empty for no selection. */
    std::string currentText() const
    {
        return label;
    }

    /** \brief Changes the selection. \param index Row or -1. \throws std::out_of_range For invalid rows. */
    QOTIK_WIDGETS_EXPORT void setCurrentIndex(int index);
    Signal<int>               currentIndexChanged; /**< Emitted after the row changes. */
    /** \brief Returns whether the list is expanded. */
    bool isOpen() const noexcept
    {
        return highlighted >= 0;
    }

    /** \brief Returns preferred field dimensions. */
    Size sizeHint() const override
    {
        return style().sizeFromContents(Control::ComboBox, {144, 0}, styleOption());
    }

    /** \brief Tests the field. \param point Local position. */
    PartId hitTest(Point point) const override
    {
        return style().hitTest(Control::ComboBox, point, styleOption());
    }

    /** \brief Returns the paint extent reported by the effective style. */
    Rect visualBounds() const override
    {
        return style().visualBounds(Control::ComboBox, styleOption());
    }

protected:
    /** \brief Returns borrowed field content for layout and painting. */
    FieldOption styleOption() const
    {
        FieldOption option;
        initStyleOption(option);
        option.text = current < 0 ? nullptr : &label;
        option.open = isOpen();
        return option;
    }

    /** \brief Draws the current label. \param painter Local painter. */
    QOTIK_WIDGETS_EXPORT void paintEvent(Painter& painter) override;
    /** \brief Returns the drop-down rectangle. */
    QOTIK_WIDGETS_EXPORT Rect popupRect() const override;
    /** \brief Paints the visible choices. \param painter Window painter. */
    QOTIK_WIDGETS_EXPORT void paintPopup(Painter& painter) override;
    /** \brief Opens or selects a choice. \param event Pointer input. */
    QOTIK_WIDGETS_EXPORT void mousePressEvent(const WidgetMouseEvent& event) override;
    /** \brief Highlights an item. \param event Pointer input. */
    QOTIK_WIDGETS_EXPORT void mouseMoveEvent(const WidgetMouseEvent& event) override;
    /** \brief Ends popup scroll bar dragging. \param event Pointer release. */
    QOTIK_WIDGETS_EXPORT void mouseReleaseEvent(const WidgetMouseEvent& event) override;
    /** \brief Stops a drag when capture is lost. */
    QOTIK_WIDGETS_EXPORT void mouseCancelEvent() override;

    /** \brief Scrolls choices while the list is open. \param event Wheel input. */
    QOTIK_WIDGETS_EXPORT void wheelEvent(const WidgetMouseEvent& event) override;

    /** \brief Navigates choices. \param event Key input. */
    QOTIK_WIDGETS_EXPORT void keyPressEvent(const KeyEvent& event) override;
    /** \brief Dismisses the list. */
    QOTIK_WIDGETS_EXPORT void focusOutEvent() override;

private:
    void         refreshModel(bool reset);
    void         refreshSelection(int index);
    void         refreshItem(ModelIndex cell);
    void         highlight(int index);
    SliderOption popupBar(Rect area) const;
    void         scrollTo(int row, const SliderOption& bar);
    int          rowHeight() const
    {
        return (std::max)(1, int(style().metric(Metric::MinimumHeight)));
    }

    int count() const
    {
        return rows;
    }

    std::shared_ptr<ItemModel> source;
    ScopedConnection           dataConnection, insertConnection, resetConnection;
    std::string                label;
    int                        rows    = 0;
    int                        current = -1, highlighted = -1, first = 0;
    int                        dragOffset  = 0;
    PartId                     scrollPress = StylePart::None;
};

/** \} */
} // namespace qotik
