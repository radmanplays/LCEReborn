#include "game/core/CriticalSection.hpp"
#include "platform/xbox360/C4JEventArrayImpl.hpp"
#include "platform/xbox360/C4JEventImpl.hpp"
#include "platform/xbox360/C4JThreadImpl.hpp"
#include "platform/xbox360/Runtime.hpp"
#include "platform/xbox360/Xbox360FileSystem.hpp"
#include "platform/xbox360/Xbox360Graphics.hpp"
#include "platform/xbox360/Xbox360Input.hpp"

#include <atomic>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <d3d9.h>
#include <xinputdefs.h>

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

void TestInputService()
{
    fake_xinput::SetController(0, 0, 0, 0, 0, 0, 0, 0, 0);
    fake_xinput::SetController(1, 1, 0x1001, 0, 0, 0, 0, 0, 0);
    fake_xinput::SetController(2, 1, 0, 32767, 0, 0, -32768, 255, 30);

    xbox360::XboxInputService input;
    xbox360::RawControllerState raw;
    bool connected = true;
    assert(input.PollController(0, raw, connected).status == xbox360::Status::NotInitialized);
    assert(input.Initialize().Succeeded());
    assert(input.Initialize().status == xbox360::Status::AlreadyInitialized);

    assert(input.PollController(0, raw, connected).Succeeded());
    assert(!connected && raw.buttons == 0);
    assert(input.PollController(1, raw, connected).Succeeded());
    assert(connected && raw.buttons == (xbox360::ButtonA | xbox360::ButtonDpadUp));
    assert(input.PollController(2, raw, connected).Succeeded());
    assert(connected && raw.leftX == 32767 && raw.rightY == -32768);
    assert(raw.leftTrigger == 255 && raw.rightTrigger == 30);
    assert(input.PollController(4, raw, connected).status == xbox360::Status::InvalidArgument);

    xbox360::ControllerState state;
    assert(input.PollState(1, state).Succeeded());
    assert(state.connected && state.connectedThisFrame);
    assert(state.leftTrigger == 0.0f && state.rightTrigger == 0.0f);
    assert(input.PollState(0, state).Succeeded());
    assert(!state.connected && !state.connectedThisFrame && !state.disconnectedThisFrame);
    assert(input.PollState(4, state).status == xbox360::Status::InvalidArgument);

    input.Shutdown();
    assert(input.PollController(0, raw, connected).status == xbox360::Status::NotInitialized);
    assert(input.Initialize().Succeeded());
    input.Shutdown();
}

void TestGraphicsService()
{
    fake_d3d9::Reset();
    xbox360::XboxGraphicsService graphics;
    assert(graphics.BeginFrame().status == xbox360::Status::NotInitialized);
    assert(graphics.Present().status == xbox360::Status::NotInitialized);
    assert(graphics.Initialize().Succeeded());
    assert(graphics.IsInitialized());
    assert(fake_d3d9::CreateCount() == 1);
    assert(graphics.Initialize().status == xbox360::Status::AlreadyInitialized);

    graphics.SetClearColor(0xFF112233u);
    assert(graphics.BeginFrame().Succeeded());
    assert(fake_d3d9::ClearCount() == 1);
    assert(fake_d3d9::LastClearFlags() == D3DCLEAR_TARGET);
    assert(fake_d3d9::LastClearColor() == 0xFF112233u);
    assert(graphics.Present().Succeeded());
    assert(fake_d3d9::PresentCount() == 1);

    graphics.Shutdown();
    assert(!graphics.IsInitialized());
    assert(fake_d3d9::ReleaseCount() == 1);
    graphics.Shutdown();
    assert(fake_d3d9::ReleaseCount() == 1);

    fake_d3d9::CreateResult() = -1;
    assert(graphics.Initialize().status == xbox360::Status::IoError);
    assert(!graphics.IsInitialized());
    fake_d3d9::CreateResult() = 0;
}

void TestFileSystemService()
{
    char root[] = "/tmp/lce-xbox360-fs-XXXXXX";
    assert(mkdtemp(root) != NULL);

    char nested[512];
    char savePath[512];
    snprintf(nested, sizeof(nested), "%s/saves/nested", root);
    snprintf(savePath, sizeof(savePath), "%s/saves/world.bin", root);

    xbox360::XboxFileSystemService files;
    size_t bytesRead = 0;
    const char payload[] = "hello world";
    assert(files.ReadFile(savePath, NULL, 0, bytesRead).status == xbox360::Status::NotInitialized);
    assert(files.Initialize().Succeeded());
    assert(files.Initialize().status == xbox360::Status::AlreadyInitialized);

    assert(files.CreateDirectories(nested).Succeeded());
    assert(files.CreateDirectories(nested).Succeeded());
    assert(files.ReadFile(savePath, NULL, 0, bytesRead).status == xbox360::Status::NotFound);
    assert(files.RemoveFile(savePath).status == xbox360::Status::NotFound);

    assert(files.WriteFileAtomic(savePath, payload, sizeof(payload) - 1).Succeeded());
    char buffer[32];
    memset(buffer, 0, sizeof(buffer));
    assert(files.ReadFile(savePath, buffer, sizeof(buffer), bytesRead).Succeeded());
    assert(bytesRead == sizeof(payload) - 1);
    assert(strcmp(buffer, payload) == 0);

    assert(files.ReadFile(savePath, buffer, 4, bytesRead).status == xbox360::Status::NoSpace);
    assert(bytesRead == sizeof(payload) - 1);

    const char replacement[] = "new";
    assert(files.WriteFileAtomic(savePath, replacement, sizeof(replacement) - 1).Succeeded());
    memset(buffer, 0, sizeof(buffer));
    assert(files.ReadFile(savePath, buffer, sizeof(buffer), bytesRead).Succeeded());
    assert(bytesRead == sizeof(replacement) - 1);
    assert(strcmp(buffer, replacement) == 0);

    assert(files.RemoveFile(savePath).Succeeded());
    assert(files.RemoveFile(savePath).status == xbox360::Status::NotFound);
    assert(files.ReadFile(savePath, buffer, sizeof(buffer), bytesRead).status == xbox360::Status::NotFound);
    assert(files.WriteFileAtomic(savePath, NULL, 1).status == xbox360::Status::InvalidArgument);

    files.Shutdown();
    assert(files.ReadFile(savePath, buffer, sizeof(buffer), bytesRead).status == xbox360::Status::NotInitialized);

    assert(rmdir(nested) == 0);
    char saves[512];
    snprintf(saves, sizeof(saves), "%s/saves", root);
    assert(rmdir(saves) == 0);
    assert(rmdir(root) == 0);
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
    TestInputService();
    TestGraphicsService();
    TestFileSystemService();
    puts("Xbox 360 platform module tests passed.");
    return 0;
}
