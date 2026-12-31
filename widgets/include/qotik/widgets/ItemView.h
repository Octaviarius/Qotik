/**
 * \file
 * \brief Shared model viewport.
 */
#pragma once
#include <qotik/core/ScopedConnection.h>
#include <qotik/widgets/ItemDelegate.h>
#include <qotik/widgets/ItemModel.h>
#include <qotik/widgets/LineEdit.h>
#include <qotik/widgets/ScrollBar.h>
#include <qotik/widgets/Widget.h>
#include <qotik/widgets/Widgets.h>

namespace qotik
{
/** \addtogroup widgets */
/** \{ */

/** \brief A scrolling viewport of equally tall rows on the GUI thread.
 * Holds a shared reference to the model. Only visible cells request display data. */
class ItemView : public Widget
{
public:
    /** \brief Creates a view with its own empty, one-column StringModel. \param parent Optional owner. */
    QOTIK_WIDGETS_EXPORT explicit ItemView(Widget* parent = nullptr);
    /** \brief Detaches model observers. */
    QOTIK_WIDGETS_EXPORT ~ItemView() override;
    /** \brief Replaces the data source and clears selection, editing and scroll position.
     * \param source Shared model, or null for a fresh empty StringModel.
     * Assigning the current model again preserves view state. */
    QOTIK_WIDGETS_EXPORT void setModel(std::shared_ptr<ItemModel> source);
    /** \brief Returns the non-null borrowed model for direct access on the GUI thread.
     * Use sharedModel() to keep it alive across a source change or view destruction. */
    ItemModel* model() const noexcept
    {
        return source.get();
    }

    /** \brief Returns a shared reference to the model. Each view retains its own selection and scroll position. */
    std::shared_ptr<ItemModel> sharedModel() const noexcept
    {
        return source;
    }

    /** \brief Returns the preferred viewport extent. */
    Size sizeHint() const override
    {
        return {200, 160};
    }

    /** \brief Returns the index at a local position, or an invalid index. \param point Local position. */
    QOTIK_WIDGETS_EXPORT ModelIndex indexAt(Point point) const;
    /** \brief Returns a cell's local bounds or an empty rectangle. \param index Displayed index. */
    QOTIK_WIDGETS_EXPORT Rect visualRect(ModelIndex index) const;
    /** \brief Returns the first row in the viewport. */
    int firstRow() const noexcept
    {
        return bar.value();
    }

    /** \brief Returns the vertical scroll bar, visible when rows exceed one page.
     * Its value and page size are in rows. Use setFirstRow() to scroll programmatically.
     */
    const ScrollBar& verticalBar() const noexcept
    {
        return bar;
    }

    /** \brief Scrolls vertically. \param row First displayed row, clamped to available pages. */
    QOTIK_WIDGETS_EXPORT void setFirstRow(int row);
    /** \brief Returns row height in logical pixels. */
    int rowHeight() const
    {
        return (std::max)(1, int(style().metric(Metric::MinimumHeight)));
    }

    /** \brief Returns the number of rows including those outside the viewport. */
    virtual int rowCount() const
    {
        return model() ? model()->rowCount() : 0;
    }

    /** \brief Returns the single selected cell, or an invalid index. */
    ModelIndex currentIndex() const noexcept
    {
        return current;
    }

    /** \brief Selects and reveals a displayed cell. \param index Cell or root to clear.
     * \return False for a foreign or hidden index. */
    QOTIK_WIDGETS_EXPORT bool setCurrentIndex(ModelIndex index);
    Signal<ModelIndex>        currentChanged; /**< Selection changed or cleared. */
    Signal<ModelIndex>        activated;      /**< User pressed Enter on the selected cell. */

    /** \brief Replaces drawing and editing policy. \param value Shared delegate or null for the default. */
    QOTIK_WIDGETS_EXPORT void setDelegate(std::shared_ptr<ItemDelegate> value);
    /** \brief Begins a single-line edit. F2 edits the current cell. Enter commits. Escape cancels.
     * \param index Displayed cell. \return True if the editor was shown. */
    QOTIK_WIDGETS_EXPORT bool edit(ModelIndex index);
    /** \brief Returns the active editor until editing ends, or null. */
    LineEdit* editor() const noexcept
    {
        return input && input->isVisible() ? input : nullptr;
    }

    /** \brief Returns the paint extent reported by the effective style. */
    Rect visualBounds() const override
    {
        StyleOption option;
        initStyleOption(option);
        return style().visualBounds(viewControl(), option);
    }

protected:
    /** \brief Returns the style ID for the viewport. */
    virtual Control viewControl() const noexcept
    {
        return Control::ListView;
    }

    /** \brief Returns the number of displayed columns. */
    virtual int columnCount() const
    {
        return 1;
    }

    /** \brief Returns a displayed cell. \param row Visual row. \param column Visual column. */
    virtual ModelIndex cell(int row, int column) const
    {
        return model() ? model()->index(row, column) : ModelIndex();
    }

    /** \brief Returns the visual row or -1. \param index Model cell. */
    virtual int rowFor(ModelIndex index) const
    {
        return index.row;
    }

    /** \brief Reacts to structural changes. \param reset True if all indices are invalid. */
    QOTIK_WIDGETS_EXPORT virtual void refresh(bool reset);
    /** \brief Paints the viewport. \param painter Local painter. */
    QOTIK_WIDGETS_EXPORT void paintEvent(Painter& painter) override;
    /** \brief Paints one cell. \param painter Local painter. \param area Cell bounds. \param index Model cell. */
    QOTIK_WIDGETS_EXPORT virtual void drawCell(Painter& painter, Rect area, ModelIndex index) const;
    /** \brief Scrolls rows. \param event Wheel input. */
    QOTIK_WIDGETS_EXPORT void wheelEvent(const WidgetMouseEvent& event) override;
    /** \brief Clamps scrolling. \param event New size. */
    QOTIK_WIDGETS_EXPORT void resizeEvent(const ResizeEvent& event) override;
    /** \brief Recomputes the page and scroll bar when inherited metrics change. */
    QOTIK_WIDGETS_EXPORT void styleChangeEvent() override;

    /** \brief Selects the cell under the pointer. \param event Pointer input. */
    QOTIK_WIDGETS_EXPORT void mousePressEvent(const WidgetMouseEvent& event) override;
    /** \brief Navigates rows and columns. \param event Key input. */
    QOTIK_WIDGETS_EXPORT void keyPressEvent(const KeyEvent& event) override;

private:
    std::shared_ptr<ItemDelegate> delegate;
    LineEdit*                     input = nullptr;
    ModelIndex                    current;
    Rect                          bounds(int row, int column) const;
    void                          arrange();
    Rect                          viewport() const
    {
        return rect().adjusted(0, 0, -bar.size().width(), 0);
    }

    ScrollBar                  bar {this};
    int                        remainder = 0;
    std::shared_ptr<ItemModel> source;
    ScopedConnection           dataConnection, insertConnection, resetConnection;
};

/** \} */
} // namespace qotik
