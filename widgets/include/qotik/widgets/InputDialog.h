/**
 * \file
 * \brief Asynchronous text input.
 */
#pragma once

#include <qotik/widgets/Dialog.h>
#include <qotik/widgets/DialogButtonBox.h>
#include <qotik/widgets/Label.h>
#include <qotik/widgets/LineEdit.h>
#include <qotik/widgets/Widgets.h>

namespace qotik
{
/** \addtogroup widgets */
/** \{ */

/** \brief Requests a single UTF-8 value. Inspect text() when finished reports acceptance. */
class InputDialog : public Dialog
{
public:
    /** \brief Creates an input field with OK and Cancel actions. */
    InputDialog()
    {
        root().setLayout<BoxLayout>(Orientation::Vertical, 12, Margins(18, 16, 18, 8));
        SizePolicy fixed;
        fixed.vertical = Policy::Fixed;
        m_field.setSizePolicy(fixed);
        using Role = DialogButtonBox::Role;
        m_buttons.addButton(Role::Accept);
        m_buttons.addButton(Role::Reject);
        m_buttons.clicked.connect([this](Role role) {
            if (role == Role::Accept)
            {
                m_field.submit();
            }
            else
            {
                reject();
            }
        });

        m_field.accepted.connect([this] { accept(); });
        resize(420, 196);
    }

    /** \brief Opens the request with its initial text selected.
     * \param parent Visible owner. \param prompt UTF-8 question.
     * \param value Initial single-line value. \return True when shown.
     */
    bool open(Window& parent, const std::string& prompt, const std::string& value = {})
    {
        if (isVisible())
        {
            return false;
        }

        m_prompt.setText(prompt);
        m_field.setText(value);
        if (!Dialog::open(parent))
        {
            return false;
        }

        m_field.setFocus();
        m_field.selectAll();
        return true;
    }

    /** \brief Returns the edited value. */
    const std::string& text() const noexcept
    {
        return m_field.text();
    }

    /** \brief Returns the owned input field for validation and presentation settings. */
    LineEdit& field() noexcept
    {
        return m_field;
    }

private:
    Label           m_prompt {&root()};
    LineEdit        m_field {&root()};
    DialogButtonBox m_buttons {&root()};
};

/** \} */
} // namespace qotik
