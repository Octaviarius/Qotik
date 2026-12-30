#ifndef QOTIK_CORE_CLASSHELPERMACROS_H
#define QOTIK_CORE_CLASSHELPERMACROS_H

#define QOTIK_DISABLE_DEFAULT_CONSTRUCTOR(Class) Class() = delete;

#define QOTIK_DISABLE_COPY(Class)                                                                                      \
    Class(const Class&)            = delete;                                                                           \
    Class& operator=(const Class&) = delete;

#define QOTIK_DISABLE_MOVE(Class)                                                                                      \
    Class(Class&&)            = delete;                                                                                \
    Class& operator=(Class&&) = delete;

#define QOTIK_DISABLE_COPY_MOVE(Class)                                                                                 \
    QOTIK_DISABLE_COPY(Class)                                                                                          \
    QOTIK_DISABLE_MOVE(Class)

#endif // QOTIK_CORE_CLASSHELPERMACROS_H
