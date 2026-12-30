#include <cstring>
#include <qotik/core/Assert.h>
#include <qotik/core/Compiler.h>
#include <qotik/core/Export.h>
#include <qotik/core/Flags.h>
#include <qotik/core/Platform.h>
#include <qotik/core/Task.h>
#include <qotik/core/Version.h>

static_assert(!QOTIK_HAS_COROUTINES, "C++11 must not enable coroutines");

enum class Access : unsigned char
{
    None,
    Read,
    Write,
    Both
};

using Permissions   = qotik::Flags<Access>;
constexpr auto both = Permissions(Access::Read) | Access::Write;

static_assert(both.testFlag(Access::Both), "Combined flags");
static_assert(!both.testFlag(Access::None), "Zero matches only an empty set");
static_assert(Permissions().testFlag(Access::None), "Empty flags");

static_assert(!std::is_convertible<int, Permissions>::value, "No integer conversion");

static_assert(QOTIK_VERSION == QOTIK_VERSION_CHECK(0, 1, 0), "Version");
static_assert(QOTIK_CXX_STANDARD >= 201103L, "Requires C++11");

#if defined(_WIN32) && !defined(QOTIK_OS_WINDOWS)
#error Missing Windows detection
#endif

#if defined(__linux__) && !defined(__ANDROID__) && !defined(QOTIK_OS_LINUX)
#error Missing Linux detection
#endif

#if defined(__x86_64__) && !defined(QOTIK_ARCH_X86_64) && !defined(_M_ARM64EC)
#error Missing x86-64 detection
#endif

int main()
{
    int count = 0;
    QOTIK_ASSERT(++count == 1);
    QOTIK_ASSERT_X(count == 1, "Assertions enabled");

#ifdef NDEBUG
    if (count != 0)
    {
        return 1;
    }
#else
    if (count != 1)
    {
        return 1;
    }
#endif

    Permissions flags = both;
    flags.setFlag(Access::Read, false);

    if (flags != Access::Write)
    {
        return 2;
    }

    flags ^= Access::Write;
    flags.setFlag(Access::Read);

    return flags == Access::Read && std::strcmp(QOTIK_VERSION_STRING, "0.1.0") == 0 ? 0 : 3;
}
