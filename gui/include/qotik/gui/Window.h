/**
 * \file
 * \brief Native top-level windows.
 */
#pragma once

#include <memory>
#include <qotik/core/ClassMacros.h>
#include <qotik/gui/Gui.h>
#include <qotik/gui/Rect.h>
#include <string>
namespace qotik
{
/** \addtogroup gui */
/** \{ */

/**
 * \brief Owns one top-level window on the GUI thread.
 *
 * Construct after Application and destroy before it on the same thread.
 * Positions locate the outer frame. Sizes describe the drawable client area.
 * All coordinates use native client pixels. Native operation errors throw
 * std::system_error. Keep this object alive until callbacks have returned.
 */
class Window
{
public:
    /** \brief Creates a hidden window. \throws std::logic_error Outside the GUI thread. */
    QOTIK_GUI_EXPORT Window();

    /** \brief Releases native resources without requesting application exit. */
    QOTIK_GUI_EXPORT virtual ~Window();

    /** \brief Sets the caption. \param text UTF-8 title. \throws std::invalid_argument For invalid UTF-8. */
    QOTIK_GUI_EXPORT void setTitle(const std::string& text);

    /** \brief Returns the client extent. */
    QOTIK_GUI_EXPORT Size size() const;

    /** \brief Returns the client bounds with origin (0, 0). */
    Rect rect() const
    {
        return {Point(), size()};
    }

    /** \brief Returns the frame position in screen coordinates. */
    QOTIK_GUI_EXPORT Point position() const;

    /** \brief Moves the frame. \param x Left coordinate. \param y Top coordinate. */
    QOTIK_GUI_EXPORT void move(int x, int y);

    /** \brief Requests a client extent subject to system limits.
     * \param width Positive width. \param height Positive height.
     * \throws std::invalid_argument For nonpositive dimensions.
     */
    QOTIK_GUI_EXPORT void resize(int width, int height);

    /** \brief Shows the window. */
    QOTIK_GUI_EXPORT void show();

    /** \brief Hides the window without leaving the main loop. */
    QOTIK_GUI_EXPORT void hide();

    /** \brief Returns whether the window has been shown and remains visible. */
    QOTIK_GUI_EXPORT bool isVisible() const;

    /** \brief Hides this window and requests exit when the last visible window closes. */
    QOTIK_GUI_EXPORT void close();

private:
    QOTIK_DISABLE_COPY_MOVE(Window)
    struct Private;
    std::unique_ptr<Private> d;
};

/** \} */
} // namespace qotik
