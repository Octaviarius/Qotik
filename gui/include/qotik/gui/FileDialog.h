/**
 * \file
 * \brief System file selection.
 */
#pragma once

#include <qotik/core/Signal.h>
#include <qotik/gui/Gui.h>
#include <qotik/gui/Window.h>
namespace qotik
{
/** \addtogroup gui */
/** \{ */

/** \brief A GUI-thread native file picker. Keep the owner and picker alive until completion.
 * The save picker can create an empty file when the user confirms a new path.
 */
class FileDialog
{
public:
    /** \brief User operation. */
    enum class Mode
    {
        Open, /**< Pick an existing file. */
        Save  /**< Confirm a destination. */
    };

    /** \brief Creates an idle picker. */
    QOTIK_GUI_EXPORT FileDialog();
    /** \brief Cancels pending delivery and requests cancellation of the native picker. */
    QOTIK_GUI_EXPORT ~FileDialog();

    /** \brief Starts one system request without running a nested event loop.
     * \param parent Visible window on this GUI thread.
     * \param mode Open or save. \param extension File suffix including the dot.
     * Empty accepts all files for Open and selects .txt for Save.
     * \return False for a busy picker, invalid suffix, unavailable service or hidden owner.
     * \throws std::invalid_argument For invalid UTF-8.
     */
    QOTIK_GUI_EXPORT bool open(Window& parent, Mode mode, const std::string& extension = {});

    Signal<std::string> finished; /**< UTF-8 path, or empty on cancellation or native failure. */
private:
    QOTIK_DISABLE_COPY_MOVE(FileDialog)
    struct Private;
    std::shared_ptr<Private> d;
};

/** \} */
} // namespace qotik
