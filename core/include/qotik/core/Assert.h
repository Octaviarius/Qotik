/**
 * \file
 * \brief Debug assertions for runtime invariants.
 */

#ifndef QOTIK_CORE_ASSERT_H
#define QOTIK_CORE_ASSERT_H

#include <cassert>

/** \addtogroup values */
/** \{ */

/**
 * \brief Checks a runtime invariant in debug builds.
 * \param condition Expression that must evaluate to true. Avoid side effects.
 *
 * A false condition triggers the standard assertion handler. Defining NDEBUG
 * suppresses evaluation of the expression.
 *
 * Keep state changes outside the assertion so release builds perform
 * the same work. Use ordinary error handling for invalid user input or
 * recoverable failures.
 *
 * \code{.cpp}
 * int remaining = 3;
 * --remaining;
 *
 * QOTIK_ASSERT(remaining >= 0);
 * \endcode
 */
#define QOTIK_ASSERT(condition) assert((condition))

/**
 * \brief Includes a diagnostic expression in a debug assertion.
 * \param condition Expression that must evaluate to true.
 * \param message Use a string literal to describe the invariant in the assertion text.
 *
 * With NDEBUG defined neither argument is evaluated.
 *
 * The message participates in the assertion expression. It must
 * evaluate to true when the condition holds. The standard assertion
 * handler determines the text printed on failure.
 */
#define QOTIK_ASSERT_X(condition, message) assert((condition) && (message))

/** \} */

#endif // QOTIK_CORE_ASSERT_H
