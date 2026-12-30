/**
 * \file
 * \brief Symbol visibility for static and shared builds.
 */

#ifndef QOTIK_CORE_EXPORT_H
#define QOTIK_CORE_EXPORT_H

#include <qotik/core/Platform.h>

/** \addtogroup environment */
/** \{ */

/**
 * \def QOTIK_EXPORT
 * \brief Marks a public function for export or import in shared builds.
 *
 * The Qotik::Core CMake target sets the build flags. The macro expands to
 * nothing in a static build. On Windows it selects DLL export or import.
 * On GCC and Clang outside Windows it selects default visibility.
 *
 * When consuming a Windows DLL without the CMake target, define
 * QOTIK_SHARED for the consumer and reserve QOTIK_BUILD_CORE for the
 * library build. All translation units must agree on the linkage mode.
 */

#if !defined(QOTIK_SHARED)
#define QOTIK_EXPORT
#elif defined(QOTIK_OS_WINDOWS)
#if defined(QOTIK_BUILD_CORE)
#define QOTIK_EXPORT __declspec(dllexport)
#else
#define QOTIK_EXPORT __declspec(dllimport)
#endif
#elif defined(__GNUC__) || defined(__clang__)
#define QOTIK_EXPORT __attribute__((visibility("default")))
#else
#define QOTIK_EXPORT
#endif

/** \} */

#endif // QOTIK_CORE_EXPORT_H
