/**
 * \file
 * \brief Popup command lists.
 */
#pragma once

#include <qotik/widgets/Action.h>
#include <qotik/widgets/Popup.h>
#include <qotik/widgets/Widgets.h>

namespace qotik
{
class Button;

/** \addtogroup widgets */
/** \{ */

/** \brief A keyboard and pointer menu with nested command lists.
 * Submenus open in the same popup. Left or Back returns to the previous level.
 */
class Menu : public Popup
{
public:
    /** \brief Creates an empty menu. \param owner Parent for lifetime and style. */
    QOTIK_WIDGETS_EXPORT explicit Menu(Widget* owner);
    /** \brief Releases menu items and submenus. */
    QOTIK_WIDGETS_EXPORT ~Menu() override;
    /** \brief Appends a shared command. \param action Command to retain. */
    QOTIK_WIDGETS_EXPORT void addAction(const std::shared_ptr<Action>& action);
    /** \brief Creates a command. \param caption Menu text. \return Shared command. */
    std::shared_ptr<Action> addAction(const std::string& caption)
    {
        auto action = std::make_shared<Action>(caption);
        addAction(action);
        return action;
    }

    /** \brief Appends a nested menu. \param caption Item title. \return Owned submenu. */
    QOTIK_WIDGETS_EXPORT Menu& addMenu(const std::string& caption);
    /** \brief Opens the first level. \param anchor Client rectangle. \return False for an empty or detached menu. */
    QOTIK_WIDGETS_EXPORT bool showAt(Rect anchor);

protected:
    /** \brief Paints the visible rows. \param painter Client painter. */
    QOTIK_WIDGETS_EXPORT void paintPopup(Painter& painter) override;
    /** \brief Navigates rows and submenus. \param event Window input. */
    QOTIK_WIDGETS_EXPORT void keyPressEvent(const KeyEvent& event) override;
    /** \brief Changes the active item. \param event Local pointer input. */
    QOTIK_WIDGETS_EXPORT void mouseMoveEvent(const WidgetMouseEvent& event) override;
    /** \brief Invokes a command. \param event Local release. */
    QOTIK_WIDGETS_EXPORT void mouseReleaseEvent(const WidgetMouseEvent& event) override;
    /** \brief Scrolls long menus. \param event Local wheel input. */
    QOTIK_WIDGETS_EXPORT void wheelEvent(const WidgetMouseEvent& event) override;

private:
    friend class Button;
    Button* m_button = nullptr;

    struct Entry
    {
        std::shared_ptr<Action> action;
        Menu*                   submenu;
        ScopedConnection        change;
    };

    std::vector<Entry> m_items;
    Rect               m_anchor;
    Menu*              m_level = this;
    Menu*              m_up    = nullptr;
    int                m_index = 0, m_first = 0, m_height = 1;
    int                rows() const;
    bool               enter(Menu* level);
    void               select(int row);
    void               activate();
    void               dismiss();
};

/** \} */
} // namespace qotik
