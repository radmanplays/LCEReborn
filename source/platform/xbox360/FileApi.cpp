// Implementation must see the native XDK declarations, not the engine aliases.
#define LCE_XBOX_FILEAPI_IMPLEMENTATION 1
#include "platform/xbox360/FileSystem.hpp"

#include <string.h>
#include <string>

extern C4JStorage* gStorage;

namespace
{
const int kMaxHandles = 64;
const size_t kMaxPath = 512;

enum HandleKind
{
    HandleNone = 0,
    HandleFile,
    HandleFind,
    HandleDirectory
};

struct HandleSlot
{
    int kind;
    HANDLE native;
    bool append;
    _WIN32_FIND_DATAA pending;
    bool hasPending;
};

HandleSlot s_handles[kMaxHandles];
CRITICAL_SECTION s_handleLock;
volatile long s_lockState = 0;

void LockHandles()
{
    const long state = InterlockedCompareExchangeRelease(&s_lockState, 1, 0);
    if (state == 0)
    {
        InitializeCriticalSection(&s_handleLock);
        s_lockState = 2;
    }
    else
    {
        while (s_lockState != 2)
            Sleep(0);
    }
    EnterCriticalSection(&s_handleLock);
}

void UnlockHandles()
{
    LeaveCriticalSection(&s_handleLock);
}

HandleSlot* FindSlot(int id)
{
    if (id <= 0 || id > kMaxHandles)
        return NULL;
    HandleSlot& slot = s_handles[id - 1];
    return slot.kind == HandleNone ? NULL : &slot;
}

int AllocateSlot()
{
    for (int index = 0; index < kMaxHandles; ++index)
    {
        if (s_handles[index].kind == HandleNone)
        {
            memset(&s_handles[index], 0, sizeof(s_handles[index]));
            return index + 1;
        }
    }
    return -1;
}

void CloseNativeHandle(HANDLE handle)
{
    if (handle != NULL && handle != INVALID_HANDLE_VALUE)
        ::CloseHandle(handle);
}

// Returns the resolved path in buffer. NULL means the path is too long or invalid.
const char* ResolvePath(const char* path, char (&buffer)[kMaxPath])
{
    if (path == NULL)
        return NULL;
    std::string resolved(path);
    if (gStorage != NULL && resolved.size() != 0)
    {
        const std::string mounted = gStorage->GetMountedPath(resolved);
        if (!mounted.empty())
            resolved = mounted;
    }
    if (resolved.size() >= kMaxPath)
        return NULL;
    memcpy(buffer, resolved.c_str(), resolved.size() + 1);
    return buffer;
}

void CopyFindData(const _WIN32_FIND_DATAA& source, _WIN32_FIND_DATAA* destination)
{
    memset(destination, 0, sizeof(*destination));
    destination->dwFileAttributes = source.dwFileAttributes;
    destination->ftCreationTime = source.ftCreationTime;
    destination->ftLastAccessTime = source.ftLastAccessTime;
    destination->ftLastWriteTime = source.ftLastWriteTime;
    destination->nFileSizeHigh = source.nFileSizeHigh;
    destination->nFileSizeLow = source.nFileSizeLow;
    memcpy(destination->cFileName, source.cFileName, sizeof(destination->cFileName) - 1);
    destination->cFileName[sizeof(destination->cFileName) - 1] = '\0';
    memcpy(destination->cAlternateFileName, source.cAlternateFileName, sizeof(destination->cAlternateFileName) - 1);
    destination->cAlternateFileName[sizeof(destination->cAlternateFileName) - 1] = '\0';
}

int FindFirstHandle(const char* fileName, _WIN32_FIND_DATAA* findData)
{
    if (fileName == NULL || findData == NULL)
        return -1;
    char resolved[kMaxPath];
    const char* path = ResolvePath(fileName, resolved);
    if (path == NULL)
        return -1;

    _WIN32_FIND_DATAA native;
    memset(&native, 0, sizeof(native));
    HANDLE handle = ::FindFirstFileA(path, &native);
    if (handle == INVALID_HANDLE_VALUE)
        return -1;
    CopyFindData(native, findData);

    LockHandles();
    const int id = AllocateSlot();
    if (id < 0)
    {
        UnlockHandles();
        CloseNativeHandle(handle);
        return -1;
    }
    HandleSlot& slot = s_handles[id - 1];
    slot.kind = HandleFind;
    slot.native = handle;
    UnlockHandles();
    return id;
}
}

unsigned int GetFileSize(int file, unsigned int* fileSizeHigh)
{
    return LceXboxGetFileSize(file, fileSizeHigh);
}

unsigned int LceXboxGetFileSize(int file, unsigned int* fileSizeHigh)
{
    LockHandles();
    HandleSlot* slot = FindSlot(file);
    HANDLE handle = (slot != NULL && slot->kind == HandleFile) ? slot->native : INVALID_HANDLE_VALUE;
    UnlockHandles();
    if (handle == INVALID_HANDLE_VALUE)
        return 0;
    DWORD high = 0;
    const DWORD size = ::GetFileSize(handle, &high);
    if (fileSizeHigh != NULL)
        *fileSizeHigh = high;
    return size == INVALID_FILE_SIZE ? 0 : size;
}

int LceXboxReadFile(int file, void* buffer, unsigned int bytesToRead, unsigned int* bytesRead, void*)
{
    LockHandles();
    HandleSlot* slot = FindSlot(file);
    HANDLE handle = (slot != NULL && slot->kind == HandleFile) ? slot->native : INVALID_HANDLE_VALUE;
    UnlockHandles();
    if (bytesRead != NULL)
        *bytesRead = 0;
    if (handle == INVALID_HANDLE_VALUE || (buffer == NULL && bytesToRead != 0))
        return 0;
    DWORD read = 0;
    const BOOL result = ::ReadFile(handle, buffer, bytesToRead, &read, NULL);
    if (bytesRead != NULL)
        *bytesRead = read;
    return result ? 1 : 0;
}

int LceXboxWriteFile(int file, const void* buffer, unsigned int bytesToWrite, unsigned int* bytesWritten, void*)
{
    LockHandles();
    HandleSlot* slot = FindSlot(file);
    HANDLE handle = (slot != NULL && slot->kind == HandleFile) ? slot->native : INVALID_HANDLE_VALUE;
    UnlockHandles();
    if (bytesWritten != NULL)
        *bytesWritten = 0;
    if (handle == INVALID_HANDLE_VALUE || (buffer == NULL && bytesToWrite != 0))
        return 0;
    DWORD written = 0;
    const BOOL result = ::WriteFile(handle, buffer, bytesToWrite, &written, NULL);
    if (bytesWritten != NULL)
        *bytesWritten = written;
    return result && written == bytesToWrite ? 1 : 0;
}

int LceXboxSetFilePointer(int file, long distanceToMove, int* distanceToMoveHigh, unsigned int moveMethod)
{
    LockHandles();
    HandleSlot* slot = FindSlot(file);
    HANDLE handle = (slot != NULL && slot->kind == HandleFile) ? slot->native : INVALID_HANDLE_VALUE;
    UnlockHandles();
    if (handle == INVALID_HANDLE_VALUE)
        return -1;
    LONG high = distanceToMoveHigh != NULL ? static_cast<LONG>(*distanceToMoveHigh) : 0;
    const DWORD position = ::SetFilePointer(handle, distanceToMove, &high, moveMethod);
    if (position == INVALID_SET_FILE_POINTER)
        return -1;
    if (distanceToMoveHigh != NULL)
        *distanceToMoveHigh = high;
    return static_cast<int>(position);
}

unsigned int LceXboxGetFileAttributesA(const char* fileName)
{
    if (fileName == NULL)
        return INVALID_FILE_ATTRIBUTES;
    char resolved[kMaxPath];
    const char* path = ResolvePath(fileName, resolved);
    if (path == NULL)
        return INVALID_FILE_ATTRIBUTES;
    return ::GetFileAttributesA(path);
}

void* LceXboxVirtualAlloc(void* address, unsigned long size, unsigned int allocationType, unsigned int protect)
{
    return ::VirtualAlloc(address, size, allocationType, protect);
}

int LceXboxVirtualFree(void* address, unsigned long size, unsigned int freeType)
{
    return ::VirtualFree(address, size, freeType) ? 1 : 0;
}

int LceXboxOpenDir(const char* path, int* directory)
{
    if (path == NULL || path[0] == '\0' || directory == NULL)
        return 0;
    char pattern[kMaxPath];
    size_t length = strlen(path);
    if (length + 3 > kMaxPath)
        return 0;
    memcpy(pattern, path, length);
    if (pattern[length - 1] != '/' && pattern[length - 1] != '\\')
        pattern[length++] = '/';
    pattern[length] = '*';
    pattern[length + 1] = '\0';

    char resolved[kMaxPath];
    const char* resolvedPattern = ResolvePath(pattern, resolved);
    if (resolvedPattern == NULL)
        return 0;

    _WIN32_FIND_DATAA native;
    memset(&native, 0, sizeof(native));
    HANDLE handle = ::FindFirstFileA(resolvedPattern, &native);
    if (handle == INVALID_HANDLE_VALUE)
        return 0;

    LockHandles();
    const int id = AllocateSlot();
    if (id < 0)
    {
        UnlockHandles();
        CloseNativeHandle(handle);
        return 0;
    }
    HandleSlot& slot = s_handles[id - 1];
    slot.kind = HandleDirectory;
    slot.native = handle;
    slot.pending = native;
    slot.hasPending = true;
    UnlockHandles();
    *directory = id;
    return 1;
}

int LceXboxReadDir(int* directory, FSDirEntry* entry)
{
    if (directory == NULL || entry == NULL)
        return 0;
    for (;;)
    {
        _WIN32_FIND_DATAA native;
        memset(&native, 0, sizeof(native));
        LockHandles();
        HandleSlot* slot = FindSlot(*directory);
        if (slot == NULL || slot->kind != HandleDirectory)
        {
            UnlockHandles();
            return 0;
        }
        HANDLE handle = slot->native;
        bool haveEntry = false;
        if (slot->hasPending)
        {
            native = slot->pending;
            slot->hasPending = false;
            haveEntry = true;
        }
        UnlockHandles();

        if (!haveEntry)
        {
            if (!::FindNextFileA(handle, &native))
                return 0;
        }
        if (strcmp(native.cFileName, ".") == 0 || strcmp(native.cFileName, "..") == 0)
            continue;

        memset(entry, 0, sizeof(*entry));
        memcpy(entry->name, native.cFileName, sizeof(entry->name) - 1);
        entry->name[sizeof(entry->name) - 1] = '\0';
        entry->isDirectory = (native.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
        entry->size = entry->isDirectory ? 0
            : (static_cast<unsigned long long>(native.nFileSizeHigh) << 32) | native.nFileSizeLow;
        return 1;
    }
}

int LceXboxCloseDir(int* directory)
{
    if (directory == NULL)
        return 0;
    HANDLE handle = INVALID_HANDLE_VALUE;
    LockHandles();
    HandleSlot* slot = FindSlot(*directory);
    if (slot != NULL && slot->kind == HandleDirectory)
    {
        handle = slot->native;
        slot->kind = HandleNone;
        slot->native = INVALID_HANDLE_VALUE;
    }
    UnlockHandles();
    if (handle == INVALID_HANDLE_VALUE)
        return 0;
    CloseNativeHandle(handle);
    return 1;
}

void LceXboxCloseHandle(int file)
{
    HANDLE handle = INVALID_HANDLE_VALUE;
    LockHandles();
    HandleSlot* slot = FindSlot(file);
    if (slot != NULL)
    {
        handle = slot->native;
        slot->kind = HandleNone;
        slot->native = INVALID_HANDLE_VALUE;
    }
    UnlockHandles();
    if (handle != INVALID_HANDLE_VALUE)
        CloseNativeHandle(handle);
}

int LceXboxCreateDirectoryA(const char* pathName, void*)
{
    if (pathName == NULL)
        return 0;
    char resolved[kMaxPath];
    const char* path = ResolvePath(pathName, resolved);
    if (path == NULL)
        return 0;
    return XboxFileSystemServiceInstance().CreateDirectories(path).Succeeded() ? 1 : 0;
}

int LceXboxRemoveDirectoryA(const char* pathName)
{
    if (pathName == NULL)
        return 0;
    char resolved[kMaxPath];
    const char* path = ResolvePath(pathName, resolved);
    if (path == NULL)
        return 0;
    return ::RemoveDirectoryA(path) ? 1 : 0;
}

int LceXboxCreateFileA(const char* fileName, unsigned int desiredAccess, unsigned int shareMode, void* securityAttributes,
                       unsigned int creationDisposition, unsigned int flagsAndAttributes, int templateFile)
{
    if (fileName == NULL)
        return -1;
    char resolved[kMaxPath];
    const char* path = ResolvePath(fileName, resolved);
    if (path == NULL)
        return -1;

    DWORD disposition = creationDisposition;
    bool append = false;
    if (creationDisposition == OPEN_ALWAYS)
    {
        disposition = OPEN_ALWAYS;
        append = true;
    }
    HANDLE native = ::CreateFileA(path, desiredAccess, shareMode, securityAttributes, disposition, flagsAndAttributes,
                                  reinterpret_cast<HANDLE>(static_cast<uintptr_t>(templateFile)));
    if (native == INVALID_HANDLE_VALUE)
    {
        // OPEN_ALWAYS creates a missing file. XDK CreateFileA takes void* security.
        return -1;
    }
    if (append)
        ::SetFilePointer(native, 0, NULL, FILE_END);

    LockHandles();
    const int id = AllocateSlot();
    if (id < 0)
    {
        UnlockHandles();
        CloseNativeHandle(native);
        return -1;
    }
    HandleSlot& slot = s_handles[id - 1];
    slot.kind = HandleFile;
    slot.native = native;
    slot.append = append;
    UnlockHandles();
    return id;
}

int LceXboxDeleteFileA(const char* fileName)
{
    if (fileName == NULL)
        return 0;
    char resolved[kMaxPath];
    const char* path = ResolvePath(fileName, resolved);
    if (path == NULL)
        return 0;
    return XboxFileSystemServiceInstance().RemoveFile(path).Succeeded() ? 1 : 0;
}

int LceXboxFindFirstFileA(const char* fileName, _WIN32_FIND_DATAA* findData)
{
    return FindFirstHandle(fileName, findData);
}

int LceXboxFindNextFileA(int findHandle, _WIN32_FIND_DATAA* findData)
{
    if (findData == NULL)
        return 0;
    LockHandles();
    HandleSlot* slot = FindSlot(findHandle);
    HANDLE handle = (slot != NULL && slot->kind == HandleFind) ? slot->native : INVALID_HANDLE_VALUE;
    UnlockHandles();
    if (handle == INVALID_HANDLE_VALUE)
        return 0;
    _WIN32_FIND_DATAA native;
    memset(&native, 0, sizeof(native));
    if (!::FindNextFileA(handle, &native))
        return 0;
    CopyFindData(native, findData);
    return 1;
}

int LceXboxMoveFileA(const char* existingFileName, const char* newFileName)
{
    if (existingFileName == NULL || newFileName == NULL)
        return 0;
    char from[kMaxPath];
    char to[kMaxPath];
    const char* resolvedFrom = ResolvePath(existingFileName, from);
    const char* resolvedTo = ResolvePath(newFileName, to);
    if (resolvedFrom == NULL || resolvedTo == NULL)
        return 0;
    return ::MoveFileExA(resolvedFrom, resolvedTo, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) ? 1 : 0;
}
