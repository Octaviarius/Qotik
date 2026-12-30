#include <qotik/core/ClassMacros.h>
#include <type_traits>

namespace
{
struct NoDefault
{
    QOTIK_DISABLE_DEFAULT_CONSTRUCTOR(NoDefault)
};

static_assert(!std::is_default_constructible<NoDefault>::value, "Default construction must be disabled");
static_assert(std::is_copy_constructible<NoDefault>::value, "Copying must remain usable");
static_assert(std::is_move_constructible<NoDefault>::value, "Moving must remain usable");

struct MoveOnly
{
    MoveOnly() = default;
    QOTIK_DISABLE_COPY(MoveOnly)
    MoveOnly(MoveOnly&&)            = default;
    MoveOnly& operator=(MoveOnly&&) = default;
};

static_assert(!std::is_copy_constructible<MoveOnly>::value, "Copy construction must be disabled");
static_assert(!std::is_copy_assignable<MoveOnly>::value, "Copy assignment must be disabled");
static_assert(std::is_move_constructible<MoveOnly>::value, "Explicit move construction must remain usable");
static_assert(std::is_move_assignable<MoveOnly>::value, "Explicit move assignment must remain usable");

struct CopyOnly
{
    CopyOnly()                           = default;
    CopyOnly(const CopyOnly&)            = default;
    CopyOnly& operator=(const CopyOnly&) = default;
    QOTIK_DISABLE_MOVE(CopyOnly)
};

static_assert(std::is_copy_constructible<CopyOnly>::value, "Explicit copy construction must remain usable");
static_assert(std::is_copy_assignable<CopyOnly>::value, "Explicit copy assignment must remain usable");
static_assert(!std::is_move_constructible<CopyOnly>::value, "Move construction must be disabled");
static_assert(!std::is_move_assignable<CopyOnly>::value, "Move assignment must be disabled");

} // namespace

namespace qotik
{
template <typename T>
class Fixed
{
public:
    Fixed() = default;

private:
    QOTIK_DISABLE_COPY_MOVE(Fixed)
};
} // namespace qotik

using qotik::Fixed;
static_assert(std::is_default_constructible<Fixed<int>>::value, "Explicit default constructor must remain usable");
static_assert(!std::is_copy_constructible<Fixed<int>>::value, "Copy construction must be disabled");
static_assert(!std::is_copy_assignable<Fixed<int>>::value, "Copy assignment must be disabled");
static_assert(!std::is_move_constructible<Fixed<int>>::value, "Move construction must be disabled");
static_assert(!std::is_move_assignable<Fixed<int>>::value, "Move assignment must be disabled");

int main()
{
    return 0;
}
