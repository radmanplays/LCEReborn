#include "platform/xbox360/Xbox360FileSystem.hpp"

#include <string.h>
#include <xtl.h>

namespace xbox360
{
namespace
{
const size_t kMaxPath = 512;
const size_t kWriteChunk = 1024 * 1024;

bool IsMissingError(DWORD error)
{
    return error == ERROR_FILE_NOT_FOUND || error == ERROR_PATH_NOT_FOUND;
}

void CloseFileHandle(HANDLE handle)
{
    if (handle != NULL && handle != INVALID_HANDLE_VALUE)
        CloseHandle(handle);
}
}

XboxFileSystemService::XboxFileSystemService() : m_initialized(false)
{
}

XboxFileSystemService::~XboxFileSystemService()
{
    Shutdown();
}

Result XboxFileSystemService::Initialize()
{
    if (m_initialized)
        return Result(Status::AlreadyInitialized);
    m_initialized = true;
    return Result();
}

void XboxFileSystemService::Shutdown()
{
    m_initialized = false;
}

Result XboxFileSystemService::ReadFile(const char* path, void* destination, size_t capacity, size_t& bytesRead)
{
    bytesRead = 0;
    if (!m_initialized)
        return Result(Status::NotInitialized);
    if (path == NULL || path[0] == '\0' || (destination == NULL && capacity != 0))
        return Result(Status::InvalidArgument);

    HANDLE handle = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (handle == INVALID_HANDLE_VALUE)
    {
        const DWORD error = GetLastError();
        return Result(IsMissingError(error) ? Status::NotFound : Status::IoError, static_cast<int>(error));
    }

    const DWORD fileSize = GetFileSize(handle, NULL);
    if (fileSize == INVALID_FILE_SIZE && GetLastError() != 0)
    {
        const DWORD error = GetLastError();
        CloseFileHandle(handle);
        return Result(Status::IoError, static_cast<int>(error));
    }
    if (capacity < fileSize)
    {
        bytesRead = fileSize;
        CloseFileHandle(handle);
        return Result(Status::NoSpace);
    }

    size_t remaining = fileSize;
    unsigned char* output = static_cast<unsigned char*>(destination);
    while (remaining != 0)
    {
        const DWORD chunk = remaining > kWriteChunk ? static_cast<DWORD>(kWriteChunk) : static_cast<DWORD>(remaining);
        DWORD read = 0;
        if (!::ReadFile(handle, output, chunk, &read, NULL) || read == 0)
        {
            const DWORD error = GetLastError();
            CloseFileHandle(handle);
            bytesRead = 0;
            return Result(Status::IoError, static_cast<int>(error));
        }
        output += read;
        remaining -= read;
    }
    CloseFileHandle(handle);
    bytesRead = fileSize;
    return Result();
}

Result XboxFileSystemService::WriteFileAtomic(const char* path, const void* data, size_t size)
{
    if (!m_initialized)
        return Result(Status::NotInitialized);
    if (path == NULL || path[0] == '\0' || (data == NULL && size != 0))
        return Result(Status::InvalidArgument);

    const size_t pathLength = strlen(path);
    if (pathLength + 5 > kMaxPath)
        return Result(Status::InvalidArgument);
    char temporaryPath[kMaxPath];
    memcpy(temporaryPath, path, pathLength);
    memcpy(temporaryPath + pathLength, ".tmp", 5);

    HANDLE handle = CreateFileA(temporaryPath, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (handle == INVALID_HANDLE_VALUE)
    {
        const DWORD error = GetLastError();
        return Result(Status::IoError, static_cast<int>(error));
    }

    const unsigned char* input = static_cast<const unsigned char*>(data);
    size_t remaining = size;
    while (remaining != 0)
    {
        const DWORD chunk = remaining > kWriteChunk ? static_cast<DWORD>(kWriteChunk) : static_cast<DWORD>(remaining);
        DWORD written = 0;
        if (!WriteFile(handle, input, chunk, &written, NULL) || written != chunk)
        {
            const DWORD error = GetLastError();
            CloseFileHandle(handle);
            DeleteFileA(temporaryPath);
            return Result(Status::IoError, static_cast<int>(error));
        }
        input += written;
        remaining -= written;
    }

    if (!FlushFileBuffers(handle))
    {
        const DWORD error = GetLastError();
        CloseFileHandle(handle);
        DeleteFileA(temporaryPath);
        return Result(Status::IoError, static_cast<int>(error));
    }
    CloseFileHandle(handle);

    if (!MoveFileExA(temporaryPath, path, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
    {
        const DWORD error = GetLastError();
        DeleteFileA(temporaryPath);
        return Result(Status::IoError, static_cast<int>(error));
    }
    return Result();
}

Result XboxFileSystemService::RemoveFile(const char* path)
{
    if (!m_initialized)
        return Result(Status::NotInitialized);
    if (path == NULL || path[0] == '\0')
        return Result(Status::InvalidArgument);

    if (!DeleteFileA(path))
    {
        const DWORD error = GetLastError();
        return Result(IsMissingError(error) ? Status::NotFound : Status::IoError, static_cast<int>(error));
    }
    return Result();
}

Result XboxFileSystemService::CreateDirectories(const char* path)
{
    if (!m_initialized)
        return Result(Status::NotInitialized);
    if (path == NULL || path[0] == '\0')
        return Result(Status::InvalidArgument);

    const size_t length = strlen(path);
    if (length + 1 > kMaxPath)
        return Result(Status::InvalidArgument);
    char buffer[kMaxPath];
    memcpy(buffer, path, length + 1);

    for (size_t index = 1; index < length; ++index)
    {
        const char character = buffer[index];
        if (character != '\\' && character != '/')
            continue;
        // Keep the drive root (for example "hdd1:\") as supplied.
        if (buffer[index - 1] == ':')
            continue;
        buffer[index] = '\0';
        if (!CreateDirectoryA(buffer, NULL))
        {
            const DWORD error = GetLastError();
            if (error != ERROR_ALREADY_EXISTS)
                return Result(Status::IoError, static_cast<int>(error));
        }
        buffer[index] = character;
    }

    if (!CreateDirectoryA(buffer, NULL))
    {
        const DWORD error = GetLastError();
        if (error != ERROR_ALREADY_EXISTS)
            return Result(Status::IoError, static_cast<int>(error));
    }
    return Result();
}
}
