#include "game/core/CriticalSection.hpp"
#include "platform/xbox360/C4JEventArrayImpl.hpp"
#include "platform/xbox360/C4JEventImpl.hpp"
#include "platform/xbox360/C4JThreadImpl.hpp"
#include "platform/xbox360/Runtime.hpp"

#include <atomic>
#include <assert.h>
#include <stdio.h>

long InterlockedCompareExchangeRelease(volatile long* destination, long exchange, long comparand);
long long InterlockedCompareExchangeRelease64(volatile long long* destination, long long exchange, long long comparand);

namespace
{
std::atomic<int> g_runs(0);
std::atomic<int> g_deleteRuns(0);

int ReturnSeven(void*)
{
    g_runs.fetch_add(1);
    return 7;
}

int DeleteOnExitEntry(void*)
{
    g_deleteRuns.fetch_add(1);
    return 0;
}

bool WaitForFlag(const std::atomic<int>& flag, int expected)
{
    for (int attempt = 0; attempt < 2000 && flag.load() != expected; ++attempt)
        Sleep(1);
    return flag.load() == expected;
}

void TestEventModes()
{
    C4JEventImpl automatic(C4JEvent::Mode0);
    automatic.Set();
    assert(automatic.WaitForSignal(0) == C4JEvent::WaitSignalled);
    assert(automatic.WaitForSignal(0) == C4JEvent::WaitTimeout);
    automatic.Set();
    automatic.Clear();
    assert(automatic.WaitForSignal(0) == C4JEvent::WaitTimeout);
    assert(automatic.WaitForSignal(5) == C4JEvent::WaitTimeout);

    C4JEventImpl manual(C4JEvent::Mode1);
    manual.Set();
    assert(manual.WaitForSignal(0) == C4JEvent::WaitSignalled);
    assert(manual.WaitForSignal(0) == C4JEvent::WaitSignalled);
    manual.Clear();
    assert(manual.WaitForSignal(0) == C4JEvent::WaitTimeout);
}

void TestEventArrayAutomaticMode()
{
    const unsigned int waitSignalled = 0;
    const unsigned int waitTimeout = 0x102;
    C4JEventArrayImpl events(3, C4JEventArray::Mode0);
    assert(events.WaitForAll(0) == waitTimeout);
    assert(events.WaitForAny(0) == waitTimeout);
    events.Set(1);
    assert(events.WaitForAny(0) == waitSignalled);
    assert(events.WaitForSingle(1, 0) == waitTimeout);
    events.SetAll();
    assert(events.WaitForAll(0) == waitSignalled);
    assert(events.WaitForAll(0) == waitTimeout);
    events.Set(2);
    assert(events.WaitForSingle(2, 0) == waitSignalled);
    assert(events.WaitForSingle(2, 0) == waitTimeout);
    events.Set(-1);
    events.Set(3);
    events.Clear(3);
    assert(events.WaitForSingle(3, 0) == waitTimeout);
}

void TestEventArrayManualMode()
{
    const unsigned int waitSignalled = 0;
    const unsigned int waitTimeout = 0x102;
    C4JEventArrayImpl events(2, C4JEventArray::Mode1);
    events.Set(1);
    assert(events.WaitForAny(0) == waitSignalled);
    assert(events.WaitForAny(0) == waitSignalled);
    events.ClearAll();
    assert(events.WaitForAny(0) == waitTimeout);
    events.SetAll();
    assert(events.WaitForAll(0) == waitSignalled);
    assert(events.WaitForAll(0) == waitSignalled);
    events.ClearAll();
    assert(events.WaitForAll(0) == waitTimeout);

    C4JEventArrayImpl empty(0, C4JEventArray::Mode0);
    assert(empty.WaitForAll(0) == waitSignalled);
    assert(empty.WaitForAny(0) == waitTimeout);
}

void TestThreadLifecycle()
{
    C4JThreadImpl::SetMainThreadID();
    assert(C4JThread::isMainThread());
    assert(C4JThread::getCurrentThread() == C4JThreadImpl::getCurrentThread());
    assert(C4JThread::getCurrentThreadName() != NULL);

    C4JThreadImpl thread(&ReturnSeven, NULL, "worker", 0);
    assert(!thread.hasStarted());
    thread.SetProcessor(2);
    assert(thread.GetProcessor() == 2);
    thread.Run();
    assert(thread.hasStarted());
    assert(thread.WaitForCompletion(1000) == C4JEvent::WaitSignalled);
    assert(!thread.isRunning());
    assert(thread.GetExitCode() == 7);
    thread.Run();
    assert(g_runs.load() == 1);
    assert(thread.getName() != NULL);

    C4JThreadImpl* detached = new C4JThreadImpl(&DeleteOnExitEntry, NULL, "delete", 0);
    detached->SetDeleteOnExit(true);
    detached->Run();
    assert(WaitForFlag(g_deleteRuns, 1));
    Sleep(20);
}

void TestCriticalSection()
{
    C4JCriticalSection criticalSection;
    InitializeCriticalSection(&criticalSection);
    EnterCriticalSection(&criticalSection);
    assert(TryEnterCriticalSection(&criticalSection) != 0);
    LeaveCriticalSection(&criticalSection);
    LeaveCriticalSection(&criticalSection);
    DeleteCriticalSection(&criticalSection);
}

void TestRuntimeHelpers()
{
    volatile long value = 0;
    assert(InterlockedCompareExchangeRelease(&value, 5, 0) == 0);
    assert(value == 5);
    assert(InterlockedCompareExchangeRelease(&value, 9, 0) == 5);
    assert(value == 5);
    volatile long long wideValue = 0;
    assert(InterlockedCompareExchangeRelease64(&wideValue, 7, 0) == 0);
    assert(wideValue == 7);
    assert(GetLastFileErrorCodeForViewer() == 0);
}
}

int main()
{
    TestEventModes();
    TestEventArrayAutomaticMode();
    TestEventArrayManualMode();
    TestThreadLifecycle();
    TestCriticalSection();
    TestRuntimeHelpers();
    puts("Xbox 360 thread, event and runtime module tests passed.");
    return 0;
}
