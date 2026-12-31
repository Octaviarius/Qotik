/**
 * \file
 * \brief Questions and notices.
 */
#pragma once

#include <qotik/widgets/Dialog.h>
#include <qotik/widgets/DialogButtonBox.h>
#include <qotik/widgets/Label.h>
#include <qotik/widgets/Widgets.h>

namespace qotik
{
/** \addtogroup widgets */
/** \{ */

/** \brief A nonblocking, single-line message or question. Use open() after setting text. */
class MessageBox : public Dialog
{
public:
    /** \brief Available message types. */
    enum class Kind
    {
        Information, /**< Informational notice. */
        Question,    /**< Confirmation with two choices. */
        Error        /**< Error notification. */
    };

    /** \brief Builds the action row. \param kind Message category. */
    explicit MessageBox(Kind kind = Kind::Information)
    {
        root().setLayout<BoxLayout>(Orientation::Vertical, 12, Margins(18, 18, 18, 12));
        setTitle(kind == Kind::Question ? "Question" : kind == Kind::Error ? "Error" : "Information");
        m_message.setAlignment(Alignment::Center);
        using Role = DialogButtonBox::Role;
        m_ok       = &m_buttons.addButton(Role::Accept, kind == Kind::Question ? "Yes" : "OK");
        if (kind == Kind::Question)
        {
            m_buttons.addButton(Role::Reject, "No");
        }

        m_buttons.clicked.connect([this](Role role) {
            if (role == Role::Accept)
            {
                accept();
            }
            else
            {
                reject();
            }
        });

        resize(340, 148);
    }

    /** \brief Updates the message and adjusts the preferred window size.
     * \param text Single-line UTF-8 message.
     */
    void setText(const std::string& text)
    {
        m_message.setText(text);
        const auto hint = root().sizeHint();
        resize((std::max)(340, hint.width() + 16), (std::max)(148, hint.height()));
    }

    /** \brief Opens the box with the default action focused. \param parent Owner.
     * \return False if the owner is already blocked.
     */
    bool open(Window& parent)
    {
        if (!Dialog::open(parent))
        {
            return false;
        }

        m_ok->setFocus();
        return true;
    }

protected:
    /** \brief Invokes the focused choice on Enter. \param event Window input. */
    void keyPressEvent(const KeyEvent& event) override
    {
        if (event.key == KeyEvent::Enter)
        {
            if (focusWidget() == m_ok)
            {
                accept();
            }
            else
            {
                reject();
            }
        }
        else
        {
            Dialog::keyPressEvent(event);
        }
    }

private:
    Button*         m_ok;
    Label           m_message {&root()};
    DialogButtonBox m_buttons {&root()};
};

/** \} */
} // namespace qotik
