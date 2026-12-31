#ifndef LCE_XBOX360_TESTS_FAKE_XTL_H
#define LCE_XBOX360_TESTS_FAKE_XTL_H

// Host test stand-in for the XDK's <xtl.h>. It implements only the Win32 calls
// used by the Xbox 360 thread, event, critical-section and runtime modules.

#include <atomic>
#include <cerrno>
#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <sys/stat.h>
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
#define INVALID_HANDLE_VALUE ((HANDLE)(long)-1)
#define INVALID_FILE_SIZE 0xFFFFFFFFu
#define GENERIC_READ 0x80000000u
#define GENERIC_WRITE 0x40000000u
#define FILE_SHARE_READ 1u
#define FILE_ATTRIBUTE_NORMAL 0x80u
#define CREATE_NEW 1u
#define CREATE_ALWAYS 2u
#define OPEN_EXISTING 3u
#define OPEN_ALWAYS 4u
#define TRUNCATE_EXISTING 5u
#define MOVEFILE_REPLACE_EXISTING 1u
#define MOVEFILE_WRITE_THROUGH 8u
#ifndef ERROR_SUCCESS
#define ERROR_SUCCESS 0L
#endif
#define ERROR_FILE_NOT_FOUND 2L
#define ERROR_PATH_NOT_FOUND 3L
#define ERROR_ALREADY_EXISTS 183L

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
    FakeHandle(bool eventHandle = false, bool fileHandle = false) : isEvent(eventHandle), isFile(fileHandle) {}
    bool isEvent;
    bool isFile;
};

struct FakeEvent : FakeHandle
{
    FakeEvent(bool manualReset, bool initialSignal) : FakeHandle(true, false)
    {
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

inline void RtlInitializeCriticalSection(CRITICAL_SECTION* criticalSection)
{
    InitializeCriticalSection(criticalSection);
}

inline void RtlInitializeCriticalSectionAndSpinCount(CRITICAL_SECTION* criticalSection, DWORD spinCount)
{
    InitializeCriticalSectionAndSpinCount(criticalSection, spinCount);
}

inline void RtlEnterCriticalSection(CRITICAL_SECTION* criticalSection)
{
    EnterCriticalSection(criticalSection);
}

inline int RtlTryEnterCriticalSection(CRITICAL_SECTION* criticalSection)
{
    return TryEnterCriticalSection(criticalSection);
}

inline void RtlLeaveCriticalSection(CRITICAL_SECTION* criticalSection)
{
    LeaveCriticalSection(criticalSection);
}

inline void RtlDeleteCriticalSection(CRITICAL_SECTION* criticalSection)
{
    DeleteCriticalSection(criticalSection);
}

namespace fake_xtl
{
struct FakeFile : FakeHandle
{
    explicit FakeFile(FILE* handle) : FakeHandle(false, true), file(handle) {}
    FILE* file;
};

inline DWORD& LastError()
{
    static thread_local DWORD error = 0;
    return error;
}

inline void SetLastError(DWORD error)
{
    LastError() = error;
}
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
    if (handle == NULL || handle == INVALID_HANDLE_VALUE)
        return FALSE;
    fake_xtl::FakeHandle* base = static_cast<fake_xtl::FakeHandle*>(handle);
    if (base->isFile)
    {
        fake_xtl::FakeFile* file = static_cast<fake_xtl::FakeFile*>(base);
        if (file->file != NULL)
            fclose(file->file);
        delete file;
        return TRUE;
    }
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
    return new fake_xtl::FakeHandle(false);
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

inline HANDLE CreateFileA(const char* fileName, DWORD desiredAccess, DWORD, void*, DWORD creationDisposition, DWORD, HANDLE)
{
    fake_xtl::SetLastError(0);
    if (fileName == NULL)
    {
        fake_xtl::SetLastError(ERROR_PATH_NOT_FOUND);
        return INVALID_HANDLE_VALUE;
    }
    const bool read = (desiredAccess & GENERIC_READ) != 0;
    const bool write = (desiredAccess & GENERIC_WRITE) != 0;
    const char* mode = NULL;
    if (creationDisposition == CREATE_ALWAYS || creationDisposition == CREATE_NEW)
        mode = "wb";
    else if (creationDisposition == OPEN_EXISTING)
        mode = (read && write) ? "r+b" : (write ? "wb" : "rb");
    else
        mode = (read && write) ? "r+b" : "wb";
    FILE* file = fopen(fileName, mode);
    if (file == NULL && creationDisposition == OPEN_ALWAYS && read && write)
        file = fopen(fileName, "w+b");
    if (file == NULL)
    {
        fake_xtl::SetLastError(errno == ENOENT ? ERROR_FILE_NOT_FOUND : ERROR_PATH_NOT_FOUND);
        return INVALID_HANDLE_VALUE;
    }
    return new fake_xtl::FakeFile(file);
}

inline DWORD GetFileSize(HANDLE handle, DWORD* high)
{
    if (handle == NULL || handle == INVALID_HANDLE_VALUE || !static_cast<fake_xtl::FakeHandle*>(handle)->isFile)
    {
        fake_xtl::SetLastError(6);
        return INVALID_FILE_SIZE;
    }
    FILE* file = static_cast<fake_xtl::FakeFile*>(static_cast<fake_xtl::FakeHandle*>(handle))->file;
    const long position = ftell(file);
    fseek(file, 0, SEEK_END);
    const long size = ftell(file);
    fseek(file, position, SEEK_SET);
    if (high != NULL)
        *high = 0;
    return size < 0 ? INVALID_FILE_SIZE : static_cast<DWORD>(size);
}

inline BOOL ReadFile(HANDLE handle, void* buffer, DWORD bytesToRead, DWORD* bytesRead, void*)
{
    if (handle == NULL || handle == INVALID_HANDLE_VALUE || !static_cast<fake_xtl::FakeHandle*>(handle)->isFile)
        return FALSE;
    FILE* file = static_cast<fake_xtl::FakeFile*>(static_cast<fake_xtl::FakeHandle*>(handle))->file;
    const size_t read = fread(buffer, 1, bytesToRead, file);
    if (bytesRead != NULL)
        *bytesRead = static_cast<DWORD>(read);
    return TRUE;
}

inline BOOL WriteFile(HANDLE handle, const void* buffer, DWORD bytesToWrite, DWORD* bytesWritten, void*)
{
    if (handle == NULL || handle == INVALID_HANDLE_VALUE || !static_cast<fake_xtl::FakeHandle*>(handle)->isFile)
        return FALSE;
    FILE* file = static_cast<fake_xtl::FakeFile*>(static_cast<fake_xtl::FakeHandle*>(handle))->file;
    const size_t written = fwrite(buffer, 1, bytesToWrite, file);
    if (bytesWritten != NULL)
        *bytesWritten = static_cast<DWORD>(written);
    return TRUE;
}

inline BOOL FlushFileBuffers(HANDLE handle)
{
    if (handle == NULL || handle == INVALID_HANDLE_VALUE || !static_cast<fake_xtl::FakeHandle*>(handle)->isFile)
        return FALSE;
    FILE* file = static_cast<fake_xtl::FakeFile*>(static_cast<fake_xtl::FakeHandle*>(handle))->file;
    return fflush(file) == 0 ? TRUE : FALSE;
}

inline BOOL DeleteFileA(const char* path)
{
    fake_xtl::SetLastError(0);
    if (path == NULL || remove(path) != 0)
    {
        fake_xtl::SetLastError(errno == ENOENT ? ERROR_FILE_NOT_FOUND : ERROR_PATH_NOT_FOUND);
        return FALSE;
    }
    return TRUE;
}

inline BOOL MoveFileExA(const char* from, const char* to, DWORD)
{
    fake_xtl::SetLastError(0);
    if (from == NULL || to == NULL || rename(from, to) != 0)
    {
        fake_xtl::SetLastError(errno == ENOENT ? ERROR_FILE_NOT_FOUND : ERROR_PATH_NOT_FOUND);
        return FALSE;
    }
    return TRUE;
}

inline BOOL CreateDirectoryA(const char* path, void*)
{
    fake_xtl::SetLastError(0);
    if (path != NULL && mkdir(path, 0777) == 0)
        return TRUE;
    if (errno == EEXIST)
    {
        fake_xtl::SetLastError(ERROR_ALREADY_EXISTS);
        return FALSE;
    }
    fake_xtl::SetLastError(errno == ENOENT ? ERROR_PATH_NOT_FOUND : ERROR_FILE_NOT_FOUND);
    return FALSE;
}

inline long InterlockedCompareExchangeRelease(volatile long* destination, long exchange, long comparand)
{
    __atomic_compare_exchange_n(destination, &comparand, exchange, false, __ATOMIC_RELEASE, __ATOMIC_RELAXED);
    return comparand;
}

inline long long InterlockedCompareExchangeRelease64(volatile long long* destination, long long exchange, long long comparand)
{
    __atomic_compare_exchange_n(destination, &comparand, exchange, false, __ATOMIC_RELEASE, __ATOMIC_RELAXED);
    return comparand;
}

inline DWORD GetLastError()
{
    return fake_xtl::LastError();
}

#endif
