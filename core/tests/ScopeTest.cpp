#include <qotik/core/ScopeGuard.h>
#include <qotik/core/ScopedValueRollback.h>
#include <utility>

int main()
{
    int calls = 0;
    int value = 1;

    try
    {
        qotik::ScopeGuard               guard([&] { ++calls; });
        qotik::ScopeGuard               moved(std::move(guard));
        qotik::ScopedValueRollback<int> restore(value, 2);

        if (value != 2)
        {
            return 1;
        }

        throw 42;
    }
    catch (int)
    {
    }

    if (calls != 1 || value != 1)
    {
        return 2;
    }

    {
        qotik::ScopeGuard guard([&] { ++calls; });
        guard.dismiss();

        qotik::ScopedValueRollback<int> restore(value);
        value = 3;
        restore.commit();
        value = 4;
    }

    return value == 3 && calls == 1 ? 0 : 3;
}
