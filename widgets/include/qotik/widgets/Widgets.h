/**
 * \file
 * \brief Registration and symbol visibility for the Widgets module.
 */
#pragma once

#include <qotik/gui/Gui.h>

/** \addtogroup widgets */
/** \{ */

/**
 * \def QOTIK_WIDGETS_EXPORT
 * \brief Exports Widgets functions from the library and imports them in consumers.
 * Link Qotik::Widgets to select the correct linkage automatically.
 */
#if !defined(QOTIK_SHARED)
#define QOTIK_WIDGETS_EXPORT
#elif defined(QOTIK_OS_WINDOWS)
#ifdef QOTIK_BUILD_WIDGETS_LIBRARY
#define QOTIK_WIDGETS_EXPORT __declspec(dllexport)
#else
#define QOTIK_WIDGETS_EXPORT __declspec(dllimport)
#endif
#else
#define QOTIK_WIDGETS_EXPORT QOTIK_EXPORT
#endif

QOTIK_DECLARE_MODULE(Widgets, QOTIK_WIDGETS_EXPORT)

namespace qotik
{
/**
 * \brief Returns true on the thread of the active Widgets module.
 * Safe to query on any thread. Returns false before startup and after shutdown.
 */
QOTIK_WIDGETS_EXPORT bool widgetsAvailable() noexcept;
} // namespace qotik

/** \} */
