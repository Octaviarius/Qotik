/**
 * \file
 * \brief Single-column lists.
 */
#pragma once

#include <qotik/widgets/ItemView.h>
#include <qotik/widgets/Widgets.h>

namespace qotik
{
/** \addtogroup widgets */
/** \{ */

/** \brief Displays the first column of one sibling group. Typing selects a matching prefix. */
class ListView : public ItemView
{
public:
    /** \brief Creates an empty control. \param parent Optional owner. */
    QOTIK_WIDGETS_EXPORT explicit ListView(Widget* parent = nullptr);

    /** \brief Releases this object's resources. */
    QOTIK_WIDGETS_EXPORT ~ListView() override;

    /** \brief Shows the children of a row. \param parent Column zero or root.
     * \return False for a foreign index or column. */
    QOTIK_WIDGETS_EXPORT bool setRootIndex(ModelIndex parent);
    /** \brief Returns the displayed parent, empty for top-level rows. */
    ModelIndex rootIndex() const noexcept
    {
        return root;
    }

    /** \brief Returns the number of items below the selected parent. */
    int rowCount() const override
    {
        return model() ? model()->rowCount(root) : 0;
    }

protected:
    /** \brief Returns a displayed cell. \param row Visual row. \param column Column zero. */
    ModelIndex cell(int row, int column) const override
    {
        return model() ? model()->index(row, column, root) : ModelIndex();
    }

    /** \brief Resets the root when the model resets. \param reset Whether old indices expired. */
    QOTIK_WIDGETS_EXPORT void refresh(bool reset) override;
    /** \brief Searches forward with wraparound. \param text Case-sensitive UTF-8 prefix. */
    QOTIK_WIDGETS_EXPORT void textInputEvent(const std::string& text) override;

private:
    ModelIndex root;
};

/** \} */
} // namespace qotik
