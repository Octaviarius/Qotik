/**
 * \file
 * \brief Expandable hierarchical data.
 */
#pragma once

#include <qotik/widgets/ItemView.h>
#include <qotik/widgets/Widgets.h>
#include <unordered_map>
#include <unordered_set>

namespace qotik
{
/** \addtogroup widgets */
/** \{ */

/** \brief Displays column zero as an indented tree. Click an arrow or use Left and Right.
 * Expansion belongs to this view and persists across insertions. */
class TreeView : public ItemView
{
public:
    /** \brief Creates an empty control. \param parent Optional owner. */
    QOTIK_WIDGETS_EXPORT explicit TreeView(Widget* parent = nullptr);

    /** \brief Releases this object's resources. */
    QOTIK_WIDGETS_EXPORT ~TreeView() override;

    /** \brief Returns visible hierarchy row count including offscreen rows. */
    int rowCount() const override
    {
        return static_cast<int>(rows.size());
    }

    /** \brief Returns whether children are expanded. \param index Branch in this model. */
    bool isExpanded(ModelIndex index) const
    {
        return index.model == model() && expanded.count(index.id) != 0;
    }

    /** \brief Expands or collapses a displayed branch. \param index Branch. \param open Expansion state. */
    QOTIK_WIDGETS_EXPORT void setExpanded(ModelIndex index, bool open);

protected:
    /** \brief Returns the style ID for the viewport. */
    Control viewControl() const noexcept override
    {
        return Control::TreeView;
    }

    /** \brief Returns the cell at a visual row. \param row Visual row. \param column Column zero. */
    QOTIK_WIDGETS_EXPORT ModelIndex cell(int row, int column) const override;
    /** \brief Returns a visual position or -1. \param index Model cell. */
    QOTIK_WIDGETS_EXPORT int rowFor(ModelIndex index) const override;
    /** \brief Rebuilds the visible hierarchy. \param reset Whether old indices expired. */
    QOTIK_WIDGETS_EXPORT void refresh(bool reset) override;
    /** \brief Draws indentation and a disclosure arrow. \param painter Local painter. \param area Row. \param index
     * Model cell. */
    QOTIK_WIDGETS_EXPORT void drawCell(Painter& painter, Rect area, ModelIndex index) const override;
    /** \brief Selects and toggles a branch. \param event Pointer input. */
    QOTIK_WIDGETS_EXPORT void mousePressEvent(const WidgetMouseEvent& event) override;
    /** \brief Navigates hierarchy levels. \param event Key input. */
    QOTIK_WIDGETS_EXPORT void keyPressEvent(const KeyEvent& event) override;

private:
    struct Row
    {
        ModelIndex index;
        int        depth;
    };

    std::vector<Row>                     rows;
    std::unordered_set<std::size_t>      expanded;
    std::unordered_map<std::size_t, int> positions;
    int                                  rowWithId(std::size_t id) const;
    Rect                                 arrow(int row) const;
};

/** \} */
} // namespace qotik
