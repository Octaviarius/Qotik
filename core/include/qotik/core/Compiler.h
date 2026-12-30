#ifndef QOTIK_CORE_COMPILER_H
#define QOTIK_CORE_COMPILER_H

#if defined(__clang__)
#define QOTIK_COMPILER_CLANG   1
#define QOTIK_COMPILER_VERSION (__clang_major__ * 10000 + __clang_minor__ * 100 + __clang_patchlevel__)
#elif defined(_MSC_VER)
#define QOTIK_COMPILER_MSVC    1
#define QOTIK_COMPILER_VERSION (_MSC_VER * 100)
#elif defined(__GNUC__)
#define QOTIK_COMPILER_GCC     1
#define QOTIK_COMPILER_VERSION (__GNUC__ * 10000 + __GNUC_MINOR__ * 100 + __GNUC_PATCHLEVEL__)
#else
#define QOTIK_COMPILER_UNKNOWN 1
#define QOTIK_COMPILER_VERSION 0
#endif

#if defined(_MSVC_LANG)
#define QOTIK_CXX_STANDARD _MSVC_LANG
#else
#define QOTIK_CXX_STANDARD __cplusplus
#endif

#if defined(__EXCEPTIONS) || defined(_CPPUNWIND) || defined(__cpp_exceptions)
#define QOTIK_HAS_EXCEPTIONS 1
#else
#define QOTIK_HAS_EXCEPTIONS 0
#endif

#if defined(__GXX_RTTI) || defined(_CPPRTTI) || defined(__cpp_rtti)
#define QOTIK_HAS_RTTI 1
#else
#define QOTIK_HAS_RTTI 0
#endif

#endif // QOTIK_CORE_COMPILER_H
