#ifndef QOTIK_CORE_PLATFORM_H
#define QOTIK_CORE_PLATFORM_H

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

#endif // QOTIK_CORE_PLATFORM_H
