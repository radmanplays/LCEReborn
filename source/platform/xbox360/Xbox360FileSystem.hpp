#ifndef PLATFORM_XBOX360_XBOX360FILESYSTEM_HPP
#define PLATFORM_XBOX360_XBOX360FILESYSTEM_HPP

#include "platform/xbox360/Xbox360Services.hpp"

namespace xbox360
{
class XboxFileSystemService : public FileSystemService
{
public:
    XboxFileSystemService();
    virtual ~XboxFileSystemService();

    virtual Result Initialize();
    virtual void Shutdown();
    virtual Result ReadFile(const char* path, void* destination, size_t capacity, size_t& bytesRead);
    virtual Result WriteFileAtomic(const char* path, const void* data, size_t size);
    virtual Result RemoveFile(const char* path);
    virtual Result CreateDirectories(const char* path);
    bool IsInitialized() const { return m_initialized; }

private:
    bool m_initialized;
};
}

#endif
