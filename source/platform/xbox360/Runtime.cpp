#include "platform/xbox360/Runtime.hpp"

unsigned int GetLastFileErrorCodeForViewer()
{
    return static_cast<unsigned int>(GetLastError());
}

void SetThreadName(unsigned int, const char*)
{
}

long InterlockedCompareExchangeRelease(volatile long* destination, long exchange, long comparand)
{
    __atomic_compare_exchange_n(destination, &comparand, exchange, false, __ATOMIC_RELEASE, __ATOMIC_RELAXED);
    return comparand;
}

long long InterlockedCompareExchangeRelease64(volatile long long* destination, long long exchange, long long comparand)
{
    __atomic_compare_exchange_n(destination, &comparand, exchange, false, __ATOMIC_RELEASE, __ATOMIC_RELAXED);
    return comparand;
}
