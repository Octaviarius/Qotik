/**
 * \file
 * \brief Tabular model data.
 */
#pragma once

#include <qotik/widgets/ItemView.h>
#include <qotik/widgets/Widgets.h>

namespace qotik
{
/** \addtogroup widgets */
/** \{ */

/** \brief Displays root rows across equally sized columns. Remainder pixels follow the same boundaries for picking and
 * painting. */
class TableView : public ItemView
{
public:
    using ItemView::ItemView;
    /** \brief Returns all root columns. */
    int columnCount() const override
    {
        return model() ? model()->columnCount() : 0;
    }

    /** \brief Toggles separators. \param visible True to outline cells. */
    void setGridVisible(bool visible)
    {
        grid = visible;
        update();
    }

    /** \brief Returns whether cell borders are enabled. */
    bool isGridVisible() const noexcept
    {
        return grid;
    }

protected:
    /** \brief Paints a cell with optional separators. \param painter Local painter. \param area Cell bounds. \param
     * index Source cell. */
    QOTIK_WIDGETS_EXPORT void drawCell(Painter& painter, Rect area, ModelIndex index) const override;

private:
    bool grid = true;
};

/** \} */
} // namespace qotik
