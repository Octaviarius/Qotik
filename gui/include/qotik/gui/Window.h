/**
 * \file
 * \brief Native top-level windows.
 */
#pragma once

#include <memory>
#include <qotik/core/ClassMacros.h>
#include <qotik/gui/Gui.h>
#include <qotik/gui/WindowEvents.h>
#include <string>

namespace qotik
{
/** \addtogroup gui */
/** \{ */

/** \brief System cursor shapes for the window client area. */
enum class Cursor
{
    Arrow,            /**< Default pointer. */
    Hand,             /**< Link or action. */
    Text,             /**< Insertion point. */
    Cross,            /**< Precise targeting. */
    Wait,             /**< Busy indicator. */
    Move,             /**< Move in any direction. */
    HorizontalResize, /**< Resize horizontally. */
    VerticalResize    /**< Resize vertically. */
};

/**
 * \brief Owns one top-level window on the GUI thread.
 *
 * Construct after Application and destroy before it on the same thread.
 * Positions locate the outer frame. Sizes describe the drawable client area.
 * Client coordinates use logical pixels at 96 DPI. Screen positions use physical pixels. Native operation errors throw
 * std::system_error. Keep this object alive until callbacks have returned.
 */
class Window
{
public:
    /** \brief Creates a hidden window. \throws std::logic_error Outside the GUI thread. */
    QOTIK_GUI_EXPORT Window();

    /** \brief Releases native resources without requesting application exit. */
    QOTIK_GUI_EXPORT virtual ~Window();

    /** \brief Returns the selected client cursor, initially Arrow. */
    QOTIK_GUI_EXPORT Cursor cursor() const noexcept;
    /** \brief Chooses a system cursor and refreshes it under the pointer.
     * \param shape Client cursor. \throws std::invalid_argument For unknown shapes. */
    QOTIK_GUI_EXPORT void setCursor(Cursor shape);

    /** \brief Sets the caption. \param text UTF-8 title. \throws std::invalid_argument For invalid UTF-8. */
    QOTIK_GUI_EXPORT void setTitle(const std::string& text);

    /** \brief Returns physical pixels per logical client pixel on the current monitor. */
    QOTIK_GUI_EXPORT float devicePixelRatio() const noexcept;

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

    /** \brief Sends a cancellable request. Closing the last visible window requests exit. */
    QOTIK_GUI_EXPORT void close();

    /** \brief Requests a deferred repaint of all client pixels. Repeated requests coalesce. */
    QOTIK_GUI_EXPORT void update();

    /** \brief Invalidates the intersection with the client rectangle.
     * \param area Client pixels to repaint. Empty requests have no effect.
     */
    QOTIK_GUI_EXPORT void update(Rect area);

    /** \brief Publishes Unicode text on the GUI thread without retrying a busy clipboard.
     * \param text UTF-8 content without embedded nulls. \return True on success.
     * \throws std::invalid_argument For invalid UTF-8 or embedded nulls.
     */
    QOTIK_GUI_EXPORT bool setClipboardText(const std::string& text);

    /** \brief Reads Unicode text on the GUI thread without retrying.
     * \param text Receives UTF-8 on success, otherwise unchanged.
     * \return False for busy, missing or malformed clipboard data.
     */
    QOTIK_GUI_EXPORT bool clipboardText(std::string& text) const;

    /** \brief Shows a transient window and suspends input to its owner until hidden.
     * No nested event loop is started. Only one direct modal child may be active.
     * \param parent Visible window on this GUI thread.
     * \return False for a visible child, hidden parent, self or already blocked owner.
     */
    QOTIK_GUI_EXPORT bool showModal(Window& parent);

    /** \brief Returns whether input is suspended by a modal child. */
    QOTIK_GUI_EXPORT bool isBlocked() const noexcept;

protected:
    /** \brief Returns the insertion bar in client coordinates for native text composition.
     * Return an empty rectangle when the target does not accept text. */
    virtual Rect inputMethodRect() const
    {
        return {};
    }

    /** \brief Receives committed text separately from physical keys. \param text UTF-8 input. */
    virtual void textInputEvent(const std::string& text)
    {
        (void)text;
    }

    /** \brief Repaints invalid pixels. Calling update() here requests a later frame.
     * \param event Borrowed damage description valid until return.
     */
    virtual void paintEvent(const PaintEvent& event)
    {
        (void)event;
    }

    /** \brief Handles a mouse press. \param event Borrowed until return. */
    virtual void mousePressEvent(const MouseEvent& event)
    {
        (void)event;
    }

    /** \brief Handles a mouse release. \param event Borrowed until return. */
    virtual void mouseReleaseEvent(const MouseEvent& event)
    {
        (void)event;
    }

    /** \brief Handles pointer motion. \param event Borrowed until return. */
    virtual void mouseMoveEvent(const MouseEvent& event)
    {
        (void)event;
    }

    /** \brief Handles a vertical wheel rotation. \param event Borrowed until return. */
    virtual void wheelEvent(const MouseEvent& event)
    {
        (void)event;
    }

    /** \brief Handles a key press or repeat. \param event Borrowed until return. */
    virtual void keyPressEvent(const KeyEvent& event)
    {
        (void)event;
    }

    /** \brief Handles a key release. \param event Borrowed until return. */
    virtual void keyReleaseEvent(const KeyEvent& event)
    {
        (void)event;
    }

    /** \brief Handles a keyboard focus change. \param event Borrowed until return. */
    virtual void focusEvent(const FocusEvent& event)
    {
        (void)event;
    }

    /** \brief Handles a client size change. \param event Borrowed until return. */
    virtual void resizeEvent(const ResizeEvent& event)
    {
        (void)event;
    }

    /** \brief Handles a close request that can be ignored. \param event Borrowed until return. */
    virtual void closeEvent(CloseEvent& event)
    {
        (void)event;
    }

    /** \brief Called when a tracked pointer leaves the client area. */
    virtual void mouseLeaveEvent()
    {
    }

    /** \brief Called when native pointer capture ends before the last button release. */
    virtual void mouseCaptureLostEvent()
    {
    }

private:
    QOTIK_DISABLE_COPY_MOVE(Window)
    friend class FileDialog;

    friend class PaintTarget;
    struct Private;
    std::unique_ptr<Private> d;
};

/** \} */
} // namespace qotik
