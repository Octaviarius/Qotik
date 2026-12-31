/**
 * \file
 * \brief Standard dialog actions.
 */
#pragma once

#include <qotik/widgets/BoxLayout.h>
#include <qotik/widgets/Button.h>
#include <qotik/widgets/Spacer.h>
#include <qotik/widgets/Widgets.h>

namespace qotik
{
/** \addtogroup widgets */
/** \{ */

/** \brief A row of right-aligned command buttons with explicit result roles. */
class DialogButtonBox : public Widget
{
public:
    /** \brief Result delivered by a button. */
    enum class Role
    {
        Accept, /**< Confirm. */
        Reject, /**< Cancel. */
        Apply   /**< Apply without closing. */
    };

    /** \brief Creates an empty row. \param parent Owner. */
    explicit DialogButtonBox(Widget* parent = nullptr)
        : Widget(parent)
    {
        setLayout<BoxLayout>(Orientation::Horizontal, 12, Margins(10, 8, 10, 8));
        SizePolicy fixed;
        fixed.vertical = Policy::Fixed;
        setSizePolicy(fixed);
    }

    /** \brief Appends a fixed-width button. \param role Result. \param caption Custom caption or empty for defaults.
     * \return Borrowed button.
     */
    Button& addButton(Role role, const std::string& caption = {})
    {
        auto* button = new Button(this);
        button->setText(caption.empty() ? (role == Role::Accept ? "OK" :
                                           role == Role::Reject ? "Cancel" :
                                                                  "Apply") :
                                          caption);
        SizePolicy fixed;
        fixed.minimum    = {80, 0};
        fixed.horizontal = Policy::Fixed;
        button->setSizePolicy(fixed);
        button->clicked.connect([this, role] { clicked(role); });
        return *button;
    }

    Signal<Role> clicked; /**< Activated role. */
private:
    Spacer spacer {Orientation::Horizontal, 1, this};
};

/** \} */
} // namespace qotik
