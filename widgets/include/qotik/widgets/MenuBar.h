/**
 * \file
 * \brief Top-level command menus.
 */
#pragma once

#include <qotik/widgets/BoxLayout.h>
#include <qotik/widgets/Button.h>
#include <qotik/widgets/Menu.h>
#include <qotik/widgets/Widgets.h>

namespace qotik
{
/** \addtogroup widgets */
/** \{ */

/** \brief A horizontal strip of menus. Activate using Alt mnemonics or keyboard focus. */
class MenuBar : public Widget
{
public:
    /** \brief Creates an empty menu bar with preferred height. \param parent Owner. */
    explicit MenuBar(Widget* parent = nullptr)
        : Widget(parent)
    {
        SizePolicy fixed;
        fixed.vertical = Policy::Fixed;
        setSizePolicy(fixed);
        setLayout<BoxLayout>(Orientation::Horizontal, 0);
    }

    /** \brief Appends a top-level menu. \param title Visible caption.
     * \param mnemonic Alt key, zero for none. \return Borrowed menu owned by the bar.
     */
    Menu& addMenu(const std::string& title, unsigned mnemonic = 0)
    {
        auto* button = new Heading(this);
        button->setText(title);
        button->setMnemonic(mnemonic);
        SizePolicy policy;
        policy.horizontal = Policy::Fixed;
        button->setSizePolicy(policy);
        auto* menu = new Menu(button);
        button->clicked.connect([button, menu] { menu->showAt(Rect(button->mapToWindow({}), button->size())); });
        return *menu;
    }

protected:
    /** \brief Draws the surface under the menu headings. \param painter Local painter. */
    void paintEvent(Painter& painter) override
    {
        StyleOption o;
        initStyleOption(o);
        style().drawPrimitive(painter, Primitive::MenuBar, o);
    }

private:
    class Heading : public Button
    {
    public:
        using Button::Button;
        Rect visualBounds() const override
        {
            return rect();
        }

        PartId hitTest(Point point) const override
        {
            return rect().contains(point) ? Body : None;
        }

        void paintEvent(Painter& painter) override
        {
            auto o      = styleOption();
            o.alignment = Alignment::Center;
            o.states.setFlag(State::Selected, isHovered() || hasFocus() || isPressed());
            style().drawControl(painter, Control::MenuItem, o);
        }
    };
};

/** \} */
} // namespace qotik
