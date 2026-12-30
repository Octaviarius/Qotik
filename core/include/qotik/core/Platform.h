/**
 * \file
 * \brief Target operating system and processor identification.
 *
 * The compiler supplies the target information. In a cross build the
 * detected OS and processor describe the device running the binary.
 * Exactly one OS macro and one architecture macro are defined, each
 * with value 1. Check them with \c defined and provide a fallback for
 * unknown targets.
 *
 * Android is checked before Linux and ARM64EC before x86-64. These
 * choices avoid reporting two targets when a compiler provides several
 * compatibility macros.
 */

#ifndef QOTIK_CORE_PLATFORM_H
#define QOTIK_CORE_PLATFORM_H

/** \addtogroup environment */
/** \{ */

#if defined(QOTIK_DOXYGEN)
// Show every target in one reference, regardless of the documentation host.
/** \brief Defined as 1 for Windows targets. */
#define QOTIK_OS_WINDOWS

/** \brief Defined as 1 for Android. Android takes precedence over Linux. */
#define QOTIK_OS_ANDROID

/** \brief Defined as 1 for Linux targets other than Android. */
#define QOTIK_OS_LINUX

/** \brief Defined as 1 for Apple platforms. */
#define QOTIK_OS_DARWIN

/** \brief Defined as 1 for FreeBSD targets. */
#define QOTIK_OS_FREEBSD

/** \brief Defined as 1 when the target OS does not match any of the listed platforms. */
#define QOTIK_OS_UNKNOWN

/** \brief Defined as 1 for 64-bit Arm targets, including ARM64EC. */
#define QOTIK_ARCH_ARM64

/** \brief Defined as 1 for 32-bit Arm targets. */
#define QOTIK_ARCH_ARM

/** \brief Defined as 1 for x86-64 targets. */
#define QOTIK_ARCH_X86_64

/** \brief Defined as 1 for 32-bit x86 targets. */
#define QOTIK_ARCH_X86

/** \brief Defined as 1 for RISC-V targets. */
#define QOTIK_ARCH_RISCV

/** \brief Defined as 1 when no supported processor family matches. */
#define QOTIK_ARCH_UNKNOWN

#else

#if defined(_WIN32)
#define QOTIK_OS_WINDOWS 1
#elif defined(__ANDROID__)
#define QOTIK_OS_ANDROID 1
#elif defined(__linux__)
#define QOTIK_OS_LINUX 1
#elif defined(__APPLE__)
#define QOTIK_OS_DARWIN 1
#elif defined(__FreeBSD__)
#define QOTIK_OS_FREEBSD 1
#else
#define QOTIK_OS_UNKNOWN 1
#endif

#if defined(__aarch64__) || defined(_M_ARM64) || defined(_M_ARM64EC)
#define QOTIK_ARCH_ARM64 1
#elif defined(__arm__) || defined(_M_ARM)
#define QOTIK_ARCH_ARM 1
#elif defined(__x86_64__) || defined(_M_X64)
#define QOTIK_ARCH_X86_64 1
#elif defined(__i386__) || defined(_M_IX86)
#define QOTIK_ARCH_X86 1
#elif defined(__riscv)
#define QOTIK_ARCH_RISCV 1
#else
#define QOTIK_ARCH_UNKNOWN 1
#endif

#endif // QOTIK_DOXYGEN

/** \} */

#endif // QOTIK_CORE_PLATFORM_H
