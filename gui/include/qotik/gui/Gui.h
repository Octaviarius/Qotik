/**
 * \file
 * \brief Registration and symbol visibility for the Gui module.
 */
#ifndef QOTIK_GUI_GUI_H
#define QOTIK_GUI_GUI_H

#include <qotik/core/Module.h>

/** \addtogroup gui */
/** \{ */

/**
 * \def QOTIK_GUI_EXPORT
 * \brief Exports Gui functions from the library and imports them in consumers.
 * Link Qotik::Gui to select the correct linkage automatically.
 */
#if !defined(QOTIK_SHARED)
#define QOTIK_GUI_EXPORT
#elif defined(QOTIK_OS_WINDOWS)
#ifdef QOTIK_BUILD_GUI_LIBRARY
#define QOTIK_GUI_EXPORT __declspec(dllexport)
#else
#define QOTIK_GUI_EXPORT __declspec(dllimport)
#endif
#else
#define QOTIK_GUI_EXPORT QOTIK_EXPORT
#endif

QOTIK_DECLARE_MODULE(Gui, QOTIK_GUI_EXPORT)

namespace qotik
{
/**
 * \brief Returns true on the thread of the active GUI application.
 * Safe to query on any thread. Returns false before startup and after shutdown.
 */
QOTIK_GUI_EXPORT bool isGuiThread() noexcept;
} // namespace qotik

/** \} */
#endif // QOTIK_GUI_GUI_H
