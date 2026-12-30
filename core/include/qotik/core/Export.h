#ifndef QOTIK_CORE_EXPORT_H
#define QOTIK_CORE_EXPORT_H

#include <qotik/core/Platform.h>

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

#endif // QOTIK_CORE_EXPORT_H
