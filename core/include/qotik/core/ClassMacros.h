/**
 * \file
 * \brief Disabling construction and assignment operations.
 */

#ifndef QOTIK_CORE_CLASSHELPERMACROS_H
#define QOTIK_CORE_CLASSHELPERMACROS_H

/** \addtogroup values */
/** \{ */

/**
 * \brief Deletes the default constructor. Declare any other constructors explicitly.
 * \param Class Unqualified name of the enclosing class.
 *
 * Use this when construction requires a resource or an initial value.
 * The macro supplies a deleted declaration inside the class definition
 * and already includes its terminating semicolon.
 */
#define QOTIK_DISABLE_DEFAULT_CONSTRUCTOR(Class) Class() = delete;

/**
 * \brief Deletes copy construction and copy assignment.
 * \param Class Unqualified name of the enclosing class.
 *
 * Declare move operations explicitly if the class should remain movable.
 */
#define QOTIK_DISABLE_COPY(Class)                                                                                      \
    Class(const Class&)            = delete;                                                                           \
    Class& operator=(const Class&) = delete;

/**
 * \brief Deletes move construction and move assignment.
 * \param Class Unqualified name of the enclosing class.
 *
 * Explicitly declare the copy operations if copying should remain available.
 */
#define QOTIK_DISABLE_MOVE(Class)                                                                                      \
    Class(Class&&)            = delete;                                                                                \
    Class& operator=(Class&&) = delete;

/**
 * \brief Deletes copy and move construction and both assignment operators.
 * \param Class Unqualified name of the enclosing class.
 *
 * Declare a default constructor explicitly if the class needs one.
 * \code{.cpp}
 * class Worker
 * {
 * public:
 *     Worker() = default;
 *
 * private:
 *     QOTIK_DISABLE_COPY_MOVE(Worker)
 * };
 * \endcode
 */
#define QOTIK_DISABLE_COPY_MOVE(Class)                                                                                 \
    QOTIK_DISABLE_COPY(Class)                                                                                          \
    QOTIK_DISABLE_MOVE(Class)

/** \} */

#endif // QOTIK_CORE_CLASSHELPERMACROS_H
