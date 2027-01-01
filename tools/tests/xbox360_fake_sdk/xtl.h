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
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <dirent.h>
#include <mutex>
#include <sys/stat.h>
#include <sys/types.h>
#include <thread>
#include <unistd.h>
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
#define INVALID_SET_FILE_POINTER 0xFFFFFFFFu
#define INVALID_FILE_ATTRIBUTES 0xFFFFFFFFu
#define GENERIC_READ 0x80000000u
#define GENERIC_WRITE 0x40000000u
#define FILE_SHARE_READ 1u
#define FILE_ATTRIBUTE_NORMAL 0x80u
#define FILE_ATTRIBUTE_DIRECTORY 0x10u
#define FILE_FLAG_SEQUENTIAL_SCAN 0x08000000u
#define FILE_BEGIN 0u
#define FILE_CURRENT 1u
#define FILE_END 2u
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
typedef unsigned long SIZE_T;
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
    WORD wYear;
    WORD wMonth;
    WORD wDayOfWeek;
    WORD wDay;
    WORD wHour;
    WORD wMinute;
    WORD wSecond;
    WORD wMilliseconds;
};
typedef _SYSTEMTIME SYSTEMTIME;

inline BOOL QueryPerformanceCounter(LARGE_INTEGER* value)
{
    value->QuadPart = std::chrono::duration_cast<std::chrono::nanoseconds>(
                          std::chrono::steady_clock::now().time_since_epoch())
                          .count();
    return TRUE;
}

inline BOOL QueryPerformanceFrequency(LARGE_INTEGER* value)
{
    value->QuadPart = 1000000000LL;
    return TRUE;
}

inline void GetSystemTime(SYSTEMTIME* value)
{
    const std::time_t now = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
    const std::tm* utc = std::gmtime(&now);
    value->wYear = static_cast<WORD>(utc->tm_year + 1900);
    value->wMonth = static_cast<WORD>(utc->tm_mon + 1);
    value->wDayOfWeek = static_cast<WORD>(utc->tm_wday);
    value->wDay = static_cast<WORD>(utc->tm_mday);
    value->wHour = static_cast<WORD>(utc->tm_hour);
    value->wMinute = static_cast<WORD>(utc->tm_min);
    value->wSecond = static_cast<WORD>(utc->tm_sec);
    value->wMilliseconds = 0;
}

struct _WIN32_FIND_DATAA
{
    DWORD dwFileAttributes;
    _FILETIME ftCreationTime;
    _FILETIME ftLastAccessTime;
    _FILETIME ftLastWriteTime;
    DWORD nFileSizeHigh;
    DWORD nFileSizeLow;
    DWORD dwReserved0;
    DWORD dwReserved1;
    char cFileName[260];
    char cAlternateFileName[14];
};
typedef _WIN32_FIND_DATAA WIN32_FIND_DATAA;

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
    FakeHandle(bool eventHandle = false, bool fileHandle = false, bool findHandle = false)
        : isEvent(eventHandle), isFile(fileHandle), isFind(findHandle)
    {
    }
    bool isEvent;
    bool isFile;
    bool isFind;
};

struct FakeFind : FakeHandle
{
    explicit FakeFind(DIR* directory, const char* directoryPath) : FakeHandle(false, false, true), dir(directory)
    {
        strncpy(path, directoryPath, sizeof(path) - 1);
        path[sizeof(path) - 1] = '\0';
    }
    DIR* dir;
    char path[512];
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
    if (base->isFind)
    {
        fake_xtl::FakeFind* find = static_cast<fake_xtl::FakeFind*>(base);
        if (find->dir != NULL)
            closedir(find->dir);
        delete find;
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

inline DWORD GetTickCount()
{
    static const auto start = std::chrono::steady_clock::now();
    return static_cast<DWORD>(std::chrono::duration_cast<std::chrono::milliseconds>(
                                  std::chrono::steady_clock::now() - start).count());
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
    else if (creationDisposition == OPEN_ALWAYS)
        mode = (read && write) ? "r+b" : "ab";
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

inline bool FakeMatchName(const char* pattern, const char* name)
{
    if (pattern == NULL || pattern[0] == '\0' || strcmp(pattern, "*") == 0)
        return true;
    if (pattern[0] == '*')
        return FakeMatchName(pattern + 1, name) || (name[0] != '\0' && FakeMatchName(pattern, name + 1));
    if (pattern[0] == '?')
        return name[0] != '\0' && FakeMatchName(pattern + 1, name + 1);
    return name[0] != '\0' && pattern[0] == name[0] && FakeMatchName(pattern + 1, name + 1);
}

inline void FakeFillFindData(const char* directory, const char* name, WIN32_FIND_DATAA* data)
{
    memset(data, 0, sizeof(*data));
    strncpy(data->cFileName, name, sizeof(data->cFileName) - 1);
    char full[1024];
    snprintf(full, sizeof(full), "%s/%s", directory, name);
    struct stat info;
    if (stat(full, &info) == 0)
    {
        data->dwFileAttributes = S_ISDIR(info.st_mode) ? FILE_ATTRIBUTE_DIRECTORY : FILE_ATTRIBUTE_NORMAL;
        data->nFileSizeLow = static_cast<DWORD>(info.st_size);
        data->nFileSizeHigh = static_cast<DWORD>(static_cast<unsigned long long>(info.st_size) >> 32);
    }
    else
    {
        data->dwFileAttributes = FILE_ATTRIBUTE_NORMAL;
    }
}

inline HANDLE FindFirstFileA(const char* pattern, WIN32_FIND_DATAA* data)
{
    fake_xtl::SetLastError(0);
    if (pattern == NULL || data == NULL)
    {
        fake_xtl::SetLastError(ERROR_PATH_NOT_FOUND);
        return INVALID_HANDLE_VALUE;
    }
    const char* slash = strrchr(pattern, '/');
    const char* backslash = strrchr(pattern, '\\');
    if (backslash != NULL && (slash == NULL || backslash > slash))
        slash = backslash;
    char directory[512];
    if (slash == NULL)
        strcpy(directory, ".");
    else if (slash == pattern)
        strcpy(directory, "/");
    else
    {
        const size_t length = static_cast<size_t>(slash - pattern);
        if (length >= sizeof(directory))
        {
            fake_xtl::SetLastError(ERROR_PATH_NOT_FOUND);
            return INVALID_HANDLE_VALUE;
        }
        memcpy(directory, pattern, length);
        directory[length] = '\0';
    }
    DIR* dir = opendir(directory);
    if (dir == NULL)
    {
        fake_xtl::SetLastError(errno == ENOENT ? ERROR_FILE_NOT_FOUND : ERROR_PATH_NOT_FOUND);
        return INVALID_HANDLE_VALUE;
    }
    const char* mask = slash == NULL ? pattern : slash + 1;
    struct dirent* entry = NULL;
    do
    {
        entry = readdir(dir);
    } while (entry != NULL && !FakeMatchName(mask, entry->d_name));
    if (entry == NULL)
    {
        closedir(dir);
        fake_xtl::SetLastError(ERROR_FILE_NOT_FOUND);
        return INVALID_HANDLE_VALUE;
    }
    FakeFillFindData(directory, entry->d_name, data);
    return new fake_xtl::FakeFind(dir, directory);
}

inline BOOL FindNextFileA(HANDLE handle, WIN32_FIND_DATAA* data)
{
    if (handle == NULL || data == NULL || !static_cast<fake_xtl::FakeHandle*>(handle)->isFind)
        return FALSE;
    fake_xtl::FakeFind* find = static_cast<fake_xtl::FakeFind*>(static_cast<fake_xtl::FakeHandle*>(handle));
    struct dirent* entry = readdir(find->dir);
    if (entry == NULL)
        return FALSE;
    FakeFillFindData(find->path, entry->d_name, data);
    return TRUE;
}

inline DWORD GetFileAttributesA(const char* path)
{
    fake_xtl::SetLastError(0);
    struct stat info;
    if (path == NULL || stat(path, &info) != 0)
    {
        fake_xtl::SetLastError(errno == ENOENT ? ERROR_FILE_NOT_FOUND : ERROR_PATH_NOT_FOUND);
        return INVALID_FILE_ATTRIBUTES;
    }
    return S_ISDIR(info.st_mode) ? FILE_ATTRIBUTE_DIRECTORY : FILE_ATTRIBUTE_NORMAL;
}

inline DWORD SetFilePointer(HANDLE handle, LONG distance, LONG* high, DWORD moveMethod)
{
    if (handle == NULL || handle == INVALID_HANDLE_VALUE || !static_cast<fake_xtl::FakeHandle*>(handle)->isFile)
        return INVALID_SET_FILE_POINTER;
    FILE* file = static_cast<fake_xtl::FakeFile*>(static_cast<fake_xtl::FakeHandle*>(handle))->file;
    long long offset = distance;
    if (high != NULL)
        offset += static_cast<long long>(*high) << 32;
    int origin = SEEK_SET;
    if (moveMethod == FILE_CURRENT)
        origin = SEEK_CUR;
    else if (moveMethod == FILE_END)
        origin = SEEK_END;
    if (fseeko(file, static_cast<off_t>(offset), origin) != 0)
        return INVALID_SET_FILE_POINTER;
    const long long position = ftello(file);
    if (high != NULL)
        *high = static_cast<LONG>(static_cast<unsigned long long>(position) >> 32);
    return static_cast<DWORD>(position);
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

inline BOOL RemoveDirectoryA(const char* path)
{
    fake_xtl::SetLastError(0);
    if (path != NULL && rmdir(path) == 0)
        return TRUE;
    fake_xtl::SetLastError(errno == ENOENT ? ERROR_FILE_NOT_FOUND : ERROR_PATH_NOT_FOUND);
    return FALSE;
}

inline void* VirtualAlloc(void* address, SIZE_T size, DWORD allocationType, DWORD)
{
    if (address != NULL)
        return address;
    if ((allocationType & 0x3000u) == 0)
        return NULL;
    return calloc(1, size == 0 ? 1 : size);
}

inline BOOL VirtualFree(void* address, SIZE_T, DWORD freeType)
{
    if (address != NULL && (freeType & 0x8000u) != 0)
        free(address);
    return TRUE;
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

inline long InterlockedCompareExchange(volatile long* destination, long exchange, long comparand)
{
    long expected = comparand;
    __atomic_compare_exchange_n(destination, &expected, exchange, false, __ATOMIC_ACQ_REL, __ATOMIC_RELAXED);
    return expected;
}

inline DWORD GetLastError()
{
    return fake_xtl::LastError();
}

#endif
