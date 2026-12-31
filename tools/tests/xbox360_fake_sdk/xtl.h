#ifndef LCE_XBOX360_TESTS_FAKE_XTL_H
#define LCE_XBOX360_TESTS_FAKE_XTL_H

// Host test stand-in for the XDK's <xtl.h>. It implements only the Win32 calls
// used by the Xbox 360 thread, event, critical-section and runtime modules.

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <mutex>
#include <thread>
#include <vector>

#define WINAPI
#define TRUE 1
#define FALSE 0
#define INFINITE 0xFFFFFFFFu
#define WAIT_OBJECT_0 0x00000000u
#define WAIT_TIMEOUT 0x00000102u
#define WAIT_FAILED 0xFFFFFFFFu
#define TLS_OUT_OF_INDEXES 0xFFFFFFFFu
#define STILL_ACTIVE 259

typedef unsigned int DWORD;
typedef int LONG;
typedef int BOOL;
typedef unsigned short WORD;
typedef void* HANDLE;
typedef void* LPVOID;
typedef const char* LPCTSTR;
typedef void* LPSECURITY_ATTRIBUTES;
typedef DWORD* LPDWORD;
typedef DWORD(WINAPI* LPTHREAD_START_ROUTINE)(LPVOID);

struct _LARGE_INTEGER
{
    struct
    {
        DWORD LowPart;
        LONG HighPart;
    } u;
    long long QuadPart;
};
typedef _LARGE_INTEGER LARGE_INTEGER;

struct _FILETIME
{
    DWORD dwLowDateTime;
    DWORD dwHighDateTime;
};
typedef _FILETIME FILETIME;

struct _SYSTEMTIME
{
    WORD year;
    WORD month;
    WORD dayOfWeek;
    WORD day;
    WORD hour;
    WORD minute;
    WORD second;
    WORD milliseconds;
};
typedef _SYSTEMTIME SYSTEMTIME;

namespace fake_xtl
{
inline std::mutex& Mutex()
{
    static std::mutex mutex;
    return mutex;
}

inline std::condition_variable& Condition()
{
    static std::condition_variable condition;
    return condition;
}

inline DWORD& ThreadId()
{
    static thread_local DWORD id = 0;
    return id;
}

inline DWORD NextThreadId()
{
    static std::atomic<DWORD> next(1);
    return next++;
}

struct FakeHandle
{
    bool isEvent;
};

struct FakeEvent : FakeHandle
{
    FakeEvent(bool manualReset, bool initialSignal)
    {
        isEvent = true;
        this->manualReset = manualReset;
        signaled = initialSignal;
        closed = false;
    }

    bool manualReset;
    bool signaled;
    bool closed;
};

inline std::vector<void*>& TlsSlots()
{
    static thread_local std::vector<void*> slots(8, NULL);
    return slots;
}
}

struct CRITICAL_SECTION
{
    std::recursive_mutex mutex;
};

inline void InitializeCriticalSection(CRITICAL_SECTION*)
{
}

inline void InitializeCriticalSectionAndSpinCount(CRITICAL_SECTION*, DWORD)
{
}

inline void EnterCriticalSection(CRITICAL_SECTION* criticalSection)
{
    criticalSection->mutex.lock();
}

inline int TryEnterCriticalSection(CRITICAL_SECTION* criticalSection)
{
    return criticalSection->mutex.try_lock() ? 1 : 0;
}

inline void LeaveCriticalSection(CRITICAL_SECTION* criticalSection)
{
    criticalSection->mutex.unlock();
}

inline void DeleteCriticalSection(CRITICAL_SECTION*)
{
}

inline HANDLE CreateEvent(LPSECURITY_ATTRIBUTES, BOOL manualReset, BOOL initialState, LPCTSTR)
{
    return new fake_xtl::FakeEvent(manualReset != FALSE, initialState != FALSE);
}

inline BOOL SetEvent(HANDLE handle)
{
    if (handle == NULL || !static_cast<fake_xtl::FakeHandle*>(handle)->isEvent)
        return FALSE;
    fake_xtl::FakeEvent* event = static_cast<fake_xtl::FakeEvent*>(static_cast<fake_xtl::FakeHandle*>(handle));
    std::lock_guard<std::mutex> lock(fake_xtl::Mutex());
    event->signaled = true;
    fake_xtl::Condition().notify_all();
    return TRUE;
}

inline BOOL ResetEvent(HANDLE handle)
{
    if (handle == NULL || !static_cast<fake_xtl::FakeHandle*>(handle)->isEvent)
        return FALSE;
    fake_xtl::FakeEvent* event = static_cast<fake_xtl::FakeEvent*>(static_cast<fake_xtl::FakeHandle*>(handle));
    std::lock_guard<std::mutex> lock(fake_xtl::Mutex());
    event->signaled = false;
    return TRUE;
}

inline BOOL CloseHandle(HANDLE handle)
{
    if (handle == NULL)
        return FALSE;
    fake_xtl::FakeHandle* base = static_cast<fake_xtl::FakeHandle*>(handle);
    if (base->isEvent)
    {
        fake_xtl::FakeEvent* event = static_cast<fake_xtl::FakeEvent*>(base);
        std::lock_guard<std::mutex> lock(fake_xtl::Mutex());
        event->closed = true;
        fake_xtl::Condition().notify_all();
    }
    return TRUE;
}

inline DWORD WaitForSingleObject(HANDLE handle, DWORD milliseconds)
{
    if (handle == NULL || !static_cast<fake_xtl::FakeHandle*>(handle)->isEvent)
        return WAIT_FAILED;
    fake_xtl::FakeEvent* event = static_cast<fake_xtl::FakeEvent*>(static_cast<fake_xtl::FakeHandle*>(handle));
    std::unique_lock<std::mutex> lock(fake_xtl::Mutex());
    const auto ready = [event] { return event->signaled || event->closed; };
    if (milliseconds == INFINITE)
    {
        fake_xtl::Condition().wait(lock, ready);
    }
    else if (!fake_xtl::Condition().wait_for(lock, std::chrono::milliseconds(milliseconds), ready))
    {
        return WAIT_TIMEOUT;
    }
    if (event->closed)
        return WAIT_FAILED;
    if (!event->manualReset)
        event->signaled = false;
    return WAIT_OBJECT_0;
}

inline DWORD WaitForMultipleObjects(DWORD count, const HANDLE* handles, BOOL waitAll, DWORD milliseconds)
{
    if (count == 0 || count > 64 || handles == NULL)
        return WAIT_FAILED;
    fake_xtl::FakeEvent* events[64];
    for (DWORD index = 0; index < count; ++index)
    {
        if (handles[index] == NULL || !static_cast<fake_xtl::FakeHandle*>(handles[index])->isEvent)
            return WAIT_FAILED;
        events[index] = static_cast<fake_xtl::FakeEvent*>(static_cast<fake_xtl::FakeHandle*>(handles[index]));
    }

    std::unique_lock<std::mutex> lock(fake_xtl::Mutex());
    const auto ready = [&] {
        for (DWORD index = 0; index < count; ++index)
        {
            if (events[index]->closed)
                return true;
        }
        if (waitAll != FALSE)
        {
            for (DWORD index = 0; index < count; ++index)
            {
                if (!events[index]->signaled)
                    return false;
            }
            return true;
        }
        for (DWORD index = 0; index < count; ++index)
        {
            if (events[index]->signaled)
                return true;
        }
        return false;
    };
    if (milliseconds == INFINITE)
    {
        fake_xtl::Condition().wait(lock, ready);
    }
    else if (!fake_xtl::Condition().wait_for(lock, std::chrono::milliseconds(milliseconds), ready))
    {
        return WAIT_TIMEOUT;
    }
    for (DWORD index = 0; index < count; ++index)
    {
        if (events[index]->closed)
            return WAIT_FAILED;
    }
    if (waitAll != FALSE)
    {
        for (DWORD index = 0; index < count; ++index)
        {
            if (!events[index]->manualReset)
                events[index]->signaled = false;
        }
        return WAIT_OBJECT_0;
    }
    for (DWORD index = 0; index < count; ++index)
    {
        if (events[index]->signaled)
        {
            if (!events[index]->manualReset)
                events[index]->signaled = false;
            return WAIT_OBJECT_0 + index;
        }
    }
    return WAIT_TIMEOUT;
}

inline DWORD GetCurrentThreadId()
{
    if (fake_xtl::ThreadId() == 0)
        fake_xtl::ThreadId() = fake_xtl::NextThreadId();
    return fake_xtl::ThreadId();
}

inline HANDLE CreateThread(LPSECURITY_ATTRIBUTES, DWORD, LPTHREAD_START_ROUTINE entry, LPVOID argument, DWORD, LPDWORD threadId)
{
    const DWORD id = fake_xtl::NextThreadId();
    if (threadId != NULL)
        *threadId = id;
    std::thread([entry, argument, id] {
        fake_xtl::ThreadId() = id;
        entry(argument);
    }).detach();
    return new fake_xtl::FakeHandle{false};
}

inline BOOL XSetThreadProcessor(HANDLE, int)
{
    return TRUE;
}

inline void Sleep(DWORD milliseconds)
{
    std::this_thread::sleep_for(std::chrono::milliseconds(milliseconds));
}

inline DWORD TlsAlloc()
{
    static std::atomic<DWORD> next(1);
    return next++;
}

inline BOOL TlsSetValue(DWORD index, LPVOID value)
{
    if (index == TLS_OUT_OF_INDEXES)
        return FALSE;
    std::vector<void*>& slots = fake_xtl::TlsSlots();
    if (index >= slots.size())
        slots.resize(index + 1, NULL);
    slots[index] = value;
    return TRUE;
}

inline LPVOID TlsGetValue(DWORD index)
{
    std::vector<void*>& slots = fake_xtl::TlsSlots();
    return index < slots.size() ? slots[index] : NULL;
}

inline DWORD GetLastError()
{
    return 0;
}

#endif
