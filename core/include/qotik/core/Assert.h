#ifndef QOTIK_CORE_ASSERT_H
#define QOTIK_CORE_ASSERT_H

#include <cassert>

#define QOTIK_ASSERT(condition)            assert((condition))
#define QOTIK_ASSERT_X(condition, message) assert((condition) && (message))

#endif // QOTIK_CORE_ASSERT_H
