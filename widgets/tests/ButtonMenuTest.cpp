#include <qotik/core/Application.h>
#include <qotik/gui/Painter.h>
#include <qotik/widgets/Button.h>
#include <qotik/widgets/CommonStyle.h>
#include <qotik/widgets/Menu.h>
#include <stdexcept>

using namespace qotik;

namespace
{
struct Host : WidgetWindow
{
    void click(Point point)
    {
        mousePressEvent({point, MouseButton::Left, 0});
        mouseReleaseEvent({point, MouseButton::Left, 0});
    }

    void key(unsigned key, bool alt = false)
    {
        const KeyEvent event {key, false, false, false, alt};
        keyPressEvent(event);
        keyReleaseEvent(event);
    }
};

struct MenuStyle : CommonStyle
{
    mutable Rect arrow;
    mutable Rect caption;
    mutable bool down = false;

    void drawPrimitive(Painter& painter, Primitive part, const StyleOption& option) const override
    {
        if (option.states.testFlag(State::HasMenu))
        {
            if (part == Primitive::Arrow)
            {
                arrow = option.rect;
                down  = option.states.testFlag(State::Pressed);
            }
            else if (part == Primitive::Text)
            {
                caption = option.rect;
            }
        }

        CommonStyle::drawPrimitive(painter, part, option);
    }
};
} // namespace

int main()
{
    Application app;
    MenuStyle   style;
    Host        host;
    host.resize(400, 240);
    host.root().setStyle(&style);
    Widget panel(&host.root());
    panel.setGeometry({20, 30, 340, 160});
    Button button(&panel);
    button.setText("More");
    button.setGeometry({12, 10, 132, 36});
    const auto plain  = button.preferredSize();
    const auto center = button.mapToWindow(button.rect().center());
    int        clicks = 0;
    button.clicked.connect([&] { ++clicks; });

    Menu menu(&button);
    button.setMenu(&menu);
    if (button.menu() != &menu || button.preferredSize().width() <= plain.width() || button.showMenu())
    {
        return 1;
    }

    int  invoked  = 0;
    auto disabled = menu.addAction("Disabled");
    disabled->setEnabled(false);
    auto action = menu.addAction("Run");
    action->triggered.connect([&] { ++invoked; });

    host.click(center);
    if (!menu.isOpen() || menu.popupRect().topLeft() != Point(32, 76) || clicks != 1 || host.mouseGrabber())
    {
        return 2;
    }

    Image frame(host.size());
    {
        Painter painter(frame);
        host.render(painter);
    }

    if (!style.down || style.arrow.isEmpty() || style.caption.isEmpty() || style.caption.right() > style.arrow.left())
    {
        return 3;
    }

    host.key(KeyEvent::Enter);
    if (!menu.isOpen() || invoked)
    {
        return 4;
    }

    host.key(KeyEvent::Down);
    host.key(KeyEvent::Enter);
    if (menu.isOpen() || !button.hasFocus() || invoked != 1)
    {
        return 5;
    }

    for (unsigned key : {KeyEvent::Space, KeyEvent::Enter})
    {
        host.key(key);
        if (!menu.isOpen())
        {
            return 6;
        }

        host.key(KeyEvent::Escape);
        if (menu.isOpen() || !button.hasFocus())
        {
            return 7;
        }
    }

    host.key(KeyEvent::Down, true);
    if (!menu.isOpen() || clicks != 3)
    {
        return 8;
    }

    host.click({menu.popupRect().right() - 5, menu.popupRect().bottom() - 6});
    if (invoked != 2 || menu.isOpen())
    {
        return 9;
    }

    host.click(center);
    host.click(center);
    if (menu.isOpen() || clicks != 4)
    {
        return 10;
    }

    host.key(KeyEvent::Down);
    if (!menu.isOpen())
    {
        return 11;
    }

    host.click({370, 200});
    if (menu.isOpen())
    {
        return 12;
    }

    button.showMenu();
    panel.setEnabled(false);
    button.click();
    if (menu.isOpen() || button.showMenu() || clicks != 4)
    {
        return 13;
    }

    panel.setEnabled(true);
    menu.setEnabled(false);
    if (button.showMenu())
    {
        return 14;
    }

    menu.setEnabled(true);
    button.showMenu();
    {
        Menu other(&button);
        other.addAction("Alternative");
        button.setMenu(&other);
        if (menu.isOpen() || !button.showMenu() || !other.isOpen())
        {
            return 15;
        }

        button.setMenu(nullptr);
        if (other.isOpen() || other.parent() != &button || button.menu() || button.preferredSize() != plain)
        {
            return 16;
        }

        button.setMenu(&other);
        button.showMenu();
    }

    if (host.hasPopup() || button.menu() || button.preferredSize() != plain)
    {
        return 17;
    }

    Menu foreign(&panel);
    try
    {
        button.setMenu(&foreign);
        return 18;
    }
    catch (const std::invalid_argument&)
    {
    }

    button.click();
    if (clicks != 5 || host.hasPopup())
    {
        return 19;
    }

    {
        Button owner(&panel);
        owner.setGeometry({0, 0, 100, 30});
        auto* owned = new Menu(&owner);
        owned->addAction("Open");
        owner.setMenu(owned);
        if (!owner.showMenu())
        {
            return 20;
        }

        owner.setVisible(false);
        if (owned->isOpen() || owner.showMenu())
        {
            return 21;
        }

        owner.setVisible(true);
        owner.click();
        if (!owned->isOpen())
        {
            return 22;
        }
    }

    return host.hasPopup() ? 23 : 0;
}
