/**
 * \file
 * \brief Application window layout.
 */
#pragma once

#include <qotik/widgets/MenuBar.h>
#include <qotik/widgets/StatusBar.h>
#include <qotik/widgets/ToolBar.h>
#include <qotik/widgets/Widgets.h>

namespace qotik
{
/** \addtogroup widgets */
/** \{ */

/** \brief A window with a menu strip, toolbar, central content and status.
 * Attach content to centralWidget(). Hide unused strips with setVisible(false).
 */
class MainWindow : public WidgetWindow
{
public:
    /** \brief Creates the standard regions and gives surplus height to the center. */
    MainWindow()
    {
        root().setLayout<BoxLayout>(Orientation::Vertical, 0);
        SizePolicy policy;
        policy.vertical = Policy::Expanding;
        m_center.setSizePolicy(policy);
    }

    /** \brief Returns the owned menu strip. */
    MenuBar& menuBar() noexcept
    {
        return m_menu;
    }

    /** \brief Returns the owned toolbar. */
    ToolBar& toolBar() noexcept
    {
        return m_tools;
    }

    /** \brief Returns the parent for application content. */
    Widget& centralWidget() noexcept
    {
        return m_center;
    }

    /** \brief Returns the owned status line. */
    StatusBar& statusBar() noexcept
    {
        return m_status;
    }

private:
    MenuBar   m_menu {&root()};
    ToolBar   m_tools {&root()};
    Widget    m_center {&root()};
    StatusBar m_status {&root()};
};

/** \} */
} // namespace qotik
