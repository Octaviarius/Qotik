/**
 * \file
 * \brief Two-column forms.
 */
#pragma once

#include <qotik/widgets/Layout.h>
#include <qotik/widgets/Widgets.h>

namespace qotik
{
/** \addtogroup widgets */
/** \{ */

/** \brief Arranges consecutive visible children in label and field pairs.
 * The label column follows its widest label. A final unpaired widget spans both columns.
 */
class FormLayout : public Layout
{
public:
    /** \brief Sets the gaps and outer margins.
     * \param spacing Horizontal and vertical gap. \param margins Outer insets.
     * \throws std::invalid_argument For negative gaps or margins.
     */
    QOTIK_WIDGETS_EXPORT explicit FormLayout(int spacing = 8, Margins margins = {});

    /** \brief Releases this object and its owned resources. */
    QOTIK_WIDGETS_EXPORT ~FormLayout() override;

protected:
    /** \brief Returns preferred row sizes combined. \param items Visible children. */
    QOTIK_WIDGETS_EXPORT Size measure(const std::vector<Widget*>& items) const override;
    /** \brief Aligns the fields. \param items Visible children. \param area Inner rectangle. */
    QOTIK_WIDGETS_EXPORT void arrange(const std::vector<Widget*>& items, Rect area) const override;

private:
    int m_gap;
};

/** \} */
} // namespace qotik
