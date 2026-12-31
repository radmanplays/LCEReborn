#ifndef PLATFORM_XBOX360_FILEAPI_HPP
#define PLATFORM_XBOX360_FILEAPI_HPP

#include <stdint.h>

#include "platform/C4JStorage.hpp"
#include "platform/xbox360/Runtime.hpp"

// The engine uses PC-style int file handles. The Xbox backend keeps XDK HANDLEs
// in an internal table and maps the engine's Win32-shaped calls onto them.
struct _WIN32_FIND_DATAA
{
    unsigned int dwFileAttributes;
    _FILETIME ftCreationTime;
    _FILETIME ftLastAccessTime;
    _FILETIME ftLastWriteTime;
    unsigned int nFileSizeHigh;
    unsigned int nFileSizeLow;
    unsigned int dwReserved0;
    unsigned int dwReserved1;
    char cFileName[260];
    char cAlternateFileName[14];
};

unsigned int LceXboxGetFileSize(int file, unsigned int* fileSizeHigh);
int LceXboxReadFile(int file, void* buffer, unsigned int bytesToRead, unsigned int* bytesRead, void* overlapped);
int LceXboxWriteFile(int file, const void* buffer, unsigned int bytesToWrite, unsigned int* bytesWritten,
                     void* overlapped);
int LceXboxSetFilePointer(int file, long distanceToMove, int* distanceToMoveHigh, unsigned int moveMethod);
unsigned int LceXboxGetFileAttributesA(const char* fileName);
void* LceXboxVirtualAlloc(void* address, unsigned long size, unsigned int allocationType, unsigned int protect);
int LceXboxVirtualFree(void* address, unsigned long size, unsigned int freeType);

int LceXboxOpenDir(const char* path, int* directory);
int LceXboxReadDir(int* directory, FSDirEntry* entry);
int LceXboxCloseDir(int* directory);
void LceXboxCloseHandle(int file);
int LceXboxCreateDirectoryA(const char* pathName, void* securityAttributes);
int LceXboxRemoveDirectoryA(const char* pathName);
int LceXboxCreateFileA(const char* fileName, unsigned int desiredAccess, unsigned int shareMode,
                       void* securityAttributes, unsigned int creationDisposition, unsigned int flagsAndAttributes,
                       int templateFile);
int LceXboxDeleteFileA(const char* fileName);
int LceXboxFindFirstFileA(const char* fileName, _WIN32_FIND_DATAA* findData);
int LceXboxFindNextFileA(int findHandle, _WIN32_FIND_DATAA* findData);
int LceXboxMoveFileA(const char* existingFileName, const char* newFileName);

#ifndef LCE_XBOX_FILEAPI_IMPLEMENTATION
// Overload of the XDK call, so member functions named GetFileSize stay intact.
unsigned int GetFileSize(int file, unsigned int* fileSizeHigh);
#ifndef LCE_XBOX_FILEAPI_NO_ALIASES
#define CreateFileA LceXboxCreateFileA
#define DeleteFileA LceXboxDeleteFileA
#define FindFirstFileA LceXboxFindFirstFileA
#define FindNextFileA LceXboxFindNextFileA
#define MoveFileA LceXboxMoveFileA
#define ReadFile LceXboxReadFile
#define WriteFile LceXboxWriteFile
#define SetFilePointer LceXboxSetFilePointer
#define GetFileAttributesA LceXboxGetFileAttributesA
#define CreateDirectoryA LceXboxCreateDirectoryA
#define OpenDir LceXboxOpenDir
#define ReadDir LceXboxReadDir
#define CloseDir LceXboxCloseDir
#define CloseHandle LceXboxCloseHandle
#define VirtualAlloc LceXboxVirtualAlloc
#define VirtualFree LceXboxVirtualFree
#endif

// XDK handles are pointers. Engine handle variables and INVALID_HANDLE_VALUE
// comparisons use int values returned by the wrappers.
#undef INVALID_HANDLE_VALUE
#define INVALID_HANDLE_VALUE (-1)
#ifndef INVALID_FILE_ATTRIBUTES
#define INVALID_FILE_ATTRIBUTES 0xFFFFFFFFu
#endif
#endif

#endif
