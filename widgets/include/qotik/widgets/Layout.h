/**
 * \file
 * \brief Automatic child layout.
 */
#pragma once

#include <qotik/gui/Rect.h>
#include <qotik/widgets/Widgets.h>
#include <vector>

namespace qotik
{
/** \addtogroup widgets */
/** \{ */

class Widget;
/** \brief A layout owned by one widget. Uses direct visible children in stacking order.
 * Implementations must leave the tree structure unchanged while measuring and arranging.
 */
class Layout
{
public:
    /** \brief Starts with no outer margins. \param margins Nonnegative insets. */
    QOTIK_WIDGETS_EXPORT explicit Layout(Margins margins = {});
    /** \brief Releases layout resources. The widget owns its children. */
    QOTIK_WIDGETS_EXPORT virtual ~Layout();
    /** \brief Returns preferred content size plus margins. \param parent Container. */
    QOTIK_WIDGETS_EXPORT Size sizeHint(const Widget& parent) const;
    /** \brief Places direct children inside the margins. \param parent Container. */
    QOTIK_WIDGETS_EXPORT void apply(Widget& parent) const;

protected:
    /** \brief Returns whether this layout also manages hidden direct children. */
    virtual bool includesHidden() const noexcept
    {
        return false;
    }

    /** \brief Returns the preferred inner extent. \param items Visible children. */
    virtual Size measure(const std::vector<Widget*>& items) const            = 0;
    /** \brief Assigns local child geometry. \param items Visible children. \param area Available space. */
    virtual void arrange(const std::vector<Widget*>& items, Rect area) const = 0;
    /** \brief Places a child subject to fixed axes and size limits. \param child Item. \param cell Allocated space. */
    QOTIK_WIDGETS_EXPORT static void place(Widget& child, Rect cell);

private:
    Margins m_margins;
};

/** \} */
} // namespace qotik
