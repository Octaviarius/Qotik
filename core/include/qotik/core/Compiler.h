/**
 * \file
 * \brief Compiler identification and enabled language features.
 *
 * Exactly one compiler family macro is defined for the translation
 * unit. Test its presence with \c defined before interpreting
 * QOTIK_COMPILER_VERSION. Feature macros are always numeric. Test
 * their value with \c \#if because a value of zero disables the feature.
 *
 * \code{.cpp}
 * static_assert(QOTIK_CXX_STANDARD >= 201103L, "Qotik requires C++11");
 * \endcode
 */

#ifndef QOTIK_CORE_COMPILER_H
#define QOTIK_CORE_COMPILER_H

/** \addtogroup environment */
/** \{ */

#if defined(QOTIK_DOXYGEN)
// Show every target in one reference, regardless of the documentation host.
/** \brief Defined as 1 for Clang, including clang-cl. */
#define QOTIK_COMPILER_CLANG

/** \brief Defined as 1 for MSVC when the Clang check did not match. */
#define QOTIK_COMPILER_MSVC

/** \brief Defined as 1 for GCC-compatible compilers after the Clang and MSVC checks. */
#define QOTIK_COMPILER_GCC

/** \brief Defined as 1 when no supported compiler family matches. */
#define QOTIK_COMPILER_UNKNOWN

/**
 * \brief Numeric compiler version for comparisons within a compiler family.
 *
 * Clang and GCC encode the major version times 10000 plus the minor
 * version times 100 plus the patch level. MSVC uses \c _MSC_VER times
 * 100. Unknown compilers report zero.
 */
#define QOTIK_COMPILER_VERSION

/** \brief Active C++ language version from _MSVC_LANG when available, otherwise __cplusplus. */
#define QOTIK_CXX_STANDARD

/** \brief Expands to 1 if the compiler reports enabled C++ exceptions, otherwise 0. */
#define QOTIK_HAS_EXCEPTIONS

/** \brief Expands to 1 if the compiler reports runtime type information, otherwise 0. */
#define QOTIK_HAS_RTTI

/**
 * \brief Expands to 1 when this translation unit supports standard C++20 coroutines.
 *
 * Tests the active language mode, compiler support and the standard library.
 * Include Task.h and guard uses of qotik::Task with \c \#if QOTIK_HAS_COROUTINES
 * in programs that also support older language modes.
 */
#define QOTIK_HAS_COROUTINES

#else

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

#if QOTIK_CXX_STANDARD >= 202002L && defined(__cpp_impl_coroutine) && __cpp_impl_coroutine >= 201902L
#if __has_include(<version>)
#include <version>
#endif
#endif

#if QOTIK_CXX_STANDARD >= 202002L && defined(__cpp_impl_coroutine) && __cpp_impl_coroutine >= 201902L                  \
    && defined(__cpp_lib_coroutine) && __cpp_lib_coroutine >= 201902L
#define QOTIK_HAS_COROUTINES 1
#else
#define QOTIK_HAS_COROUTINES 0
#endif

#endif // QOTIK_DOXYGEN

/** \} */

#endif // QOTIK_CORE_COMPILER_H
