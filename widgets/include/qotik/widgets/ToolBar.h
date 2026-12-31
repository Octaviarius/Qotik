/**
 * \file
 * \brief Action toolbars.
 */
#pragma once

#include <qotik/widgets/BoxLayout.h>
#include <qotik/widgets/Separator.h>
#include <qotik/widgets/ToolButton.h>
#include <qotik/widgets/Widgets.h>

namespace qotik
{
/** \addtogroup widgets */
/** \{ */

/** \brief A strip of compact commands. Owns the visual controls and shares their actions. */
class ToolBar : public Widget
{
public:
    /** \brief Creates an empty strip. \param parent Owner. \param axis Command direction. */
    explicit ToolBar(Widget* parent = nullptr, Orientation axis = Orientation::Horizontal)
        : Widget(parent)
        , m_axis(axis)
    {
        SizePolicy policy;
        (axis == Orientation::Horizontal ? policy.vertical : policy.horizontal) = Policy::Fixed;
        setSizePolicy(policy);
        setLayout<BoxLayout>(axis, 8, Margins(10, 8, 10, 8));
    }

    /** \brief Appends a tool. \param action Shared command. \return Borrowed button. */
    ToolButton& addAction(const std::shared_ptr<Action>& action)
    {
        auto* button = new ToolButton(this);
        button->setAction(action);
        SizePolicy fixed;
        (m_axis == Orientation::Horizontal ? fixed.horizontal : fixed.vertical) = Policy::Fixed;
        button->setSizePolicy(fixed);
        return *button;
    }

    /** \brief Adds a divider between groups of actions. */
    void addSeparator()
    {
        new Separator(this, m_axis == Orientation::Horizontal ? Orientation::Vertical : Orientation::Horizontal);
    }

private:
    Orientation m_axis;
};

/** \} */
} // namespace qotik
