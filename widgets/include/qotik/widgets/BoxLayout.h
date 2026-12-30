/**
 * \file
 * \brief Linear child layout.
 */
#pragma once

#include <qotik/widgets/Layout.h>
#include <qotik/widgets/SizePolicy.h>
#include <qotik/widgets/Widgets.h>

namespace qotik
{
/** \addtogroup widgets */
/** \{ */

/** \brief Lays out visible children in order along one axis. Expanding items receive surplus first.
 * Fixed sizes and minimum sizes take precedence over available space. The parent clips overflow.
 */
class BoxLayout : public Layout
{
public:
    /** \brief Configures the layout. \param direction Flow axis. \param spacing Gap in logical pixels.
     * \param margins Outer padding. \throws std::invalid_argument For negative spacing or margins. */
    QOTIK_WIDGETS_EXPORT explicit BoxLayout(Orientation direction, int spacing = 0, Margins margins = {});

    /** \brief Releases this object's resources. */
    QOTIK_WIDGETS_EXPORT ~BoxLayout() override;

protected:
    /** \brief Measures one line. \param items Visible children. \return Preferred inner size. */
    QOTIK_WIDGETS_EXPORT Size measure(const std::vector<Widget*>& items) const override;
    /** \brief Distributes space along the flow axis. \param items Visible children. \param area Inner bounds. */
    QOTIK_WIDGETS_EXPORT void arrange(const std::vector<Widget*>& items, Rect area) const override;

private:
    bool horizontal;
    int  gap;
};

/** \} */
} // namespace qotik
