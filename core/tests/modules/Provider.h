#ifndef QOTIK_TESTS_MODULES_PROVIDER_H
#define QOTIK_TESTS_MODULES_PROVIDER_H

#include <qotik/core/Module.h>

#if defined(QOTIK_SHARED) && defined(QOTIK_OS_WINDOWS)
#if defined(ModuleProvider_EXPORTS)
#define QOTIK_PROVIDER_EXPORT __declspec(dllexport)
#else
#define QOTIK_PROVIDER_EXPORT __declspec(dllimport)
#endif
#else
#define QOTIK_PROVIDER_EXPORT
#endif

QOTIK_DECLARE_MODULE(Provider, QOTIK_PROVIDER_EXPORT)

#endif // QOTIK_TESTS_MODULES_PROVIDER_H
