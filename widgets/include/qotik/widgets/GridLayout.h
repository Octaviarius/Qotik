/**
 * \file
 * \brief Automatic grid placement.
 */
#pragma once

#include <qotik/widgets/Layout.h>
#include <qotik/widgets/Widgets.h>

namespace qotik
{
/** \addtogroup widgets */
/** \{ */

/** \brief Fills rows from left to right with shared column and row constraints. */
class GridLayout : public Layout
{
public:
    /** \brief Configures the grid. \param columns Positive column count. \param spacing Gap between cells.
     * \param margins Outer padding. \throws std::invalid_argument For invalid dimensions. */
    QOTIK_WIDGETS_EXPORT explicit GridLayout(int columns, int spacing = 0, Margins margins = {});

    /** \brief Releases this object's resources. */
    QOTIK_WIDGETS_EXPORT ~GridLayout() override;

protected:
    /** \brief Measures rows and columns. \param items Visible children. \return Preferred inner size. */
    QOTIK_WIDGETS_EXPORT Size measure(const std::vector<Widget*>& items) const override;
    /** \brief Places items in row order. \param items Visible children. \param area Inner bounds. */
    QOTIK_WIDGETS_EXPORT void arrange(const std::vector<Widget*>& items, Rect area) const override;

private:
    std::size_t count;
    int         gap;
};

/** \} */
} // namespace qotik
