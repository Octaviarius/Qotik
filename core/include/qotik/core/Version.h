/**
 * \file
 * \brief Compile-time version comparisons.
 */

#ifndef QOTIK_CORE_VERSION_H
#define QOTIK_CORE_VERSION_H

/** \addtogroup environment */
/** \{ */

/** \brief Major version of the Qotik headers. */
#define QOTIK_VERSION_MAJOR 0

/** \brief Minor version of the Qotik headers. */
#define QOTIK_VERSION_MINOR 2

/** \brief Patch version of the Qotik headers. */
#define QOTIK_VERSION_PATCH 0

/**
 * \brief Packs a version for comparisons with QOTIK_VERSION in preprocessor conditions.
 * \param major Major version in the high byte.
 * \param minor Minor version in the middle byte.
 * \param patch Patch version in the low byte.
 * \return A packed integer. Use values from 0 to 255 for each component.
 *
 * The macro shifts each component into place without checking its
 * range. Compare the packed number when testing a minimum header
 * version. QOTIK_VERSION_STRING is intended for display.
 *
 * \code{.cpp}
 * static_assert(QOTIK_VERSION >= QOTIK_VERSION_CHECK(0, 2, 0), "Qotik 0.2.0 or later required");
 * \endcode
 */
#define QOTIK_VERSION_CHECK(major, minor, patch) (((major) << 16) | ((minor) << 8) | (patch))

/**
 * \brief Packed version of the Qotik headers. Compare with QOTIK_VERSION_CHECK.
 *
 * The value is resolved at compile time. It cannot identify a different
 * shared library loaded at runtime.
 */
#define QOTIK_VERSION QOTIK_VERSION_CHECK(QOTIK_VERSION_MAJOR, QOTIK_VERSION_MINOR, QOTIK_VERSION_PATCH)

/** \cond */
#define QOTIK_INTERNAL_STRINGIFY_VALUE(value) #value
#define QOTIK_INTERNAL_STRINGIFY(value)       QOTIK_INTERNAL_STRINGIFY_VALUE(value)
/** \endcond */

/**
 * \brief Dotted version string assembled from the three numeric version macros.
 *
 * The result is a string literal and can be concatenated with adjacent literals
 * at compile time. No runtime conversion or allocation is required.
 * \code{.cpp}
 * constexpr char banner[] = "Qotik " QOTIK_VERSION_STRING;
 * \endcode
 */
#define QOTIK_VERSION_STRING                                                                                           \
    QOTIK_INTERNAL_STRINGIFY(QOTIK_VERSION_MAJOR)                                                                      \
    "." QOTIK_INTERNAL_STRINGIFY(QOTIK_VERSION_MINOR) "." QOTIK_INTERNAL_STRINGIFY(QOTIK_VERSION_PATCH)

/** \} */

#endif // QOTIK_CORE_VERSION_H
