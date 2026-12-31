#include "platform/xbox360/FileSystem.hpp"

#include <stdio.h>
#include <string.h>
#include <xtl.h>

xbox360::XboxFileSystemService& XboxFileSystemServiceInstance()
{
    static xbox360::XboxFileSystemService service;
    static bool initialized = false;
    if (!initialized)
    {
        service.Initialize();
        initialized = true;
    }
    return service;
}

bool XboxCreateDirectories(const char* path)
{
    if (path == NULL)
        return false;
    return LceXboxCreateDirectoryA(path, NULL) != 0;
}

bool XboxRename(const char* from, const char* to)
{
    if (from == NULL || to == NULL)
        return false;
    return LceXboxMoveFileA(from, to) != 0;
}

bool XboxRemoveAll(const char* path)
{
    if (path == NULL || path[0] == '\0')
        return false;
    const unsigned int attributes = LceXboxGetFileAttributesA(path);
    if (attributes == INVALID_FILE_ATTRIBUTES)
        return true;
    if ((attributes & FILE_ATTRIBUTE_DIRECTORY) == 0)
        return LceXboxDeleteFileA(path) != 0;

    int directory = 0;
    if (!LceXboxOpenDir(path, &directory))
        return false;
    char child[512];
    FSDirEntry entry;
    bool result = true;
    while (LceXboxReadDir(&directory, &entry))
    {
        if (strcmp(entry.name, ".") == 0 || strcmp(entry.name, "..") == 0)
            continue;
        const int written = snprintf(child, sizeof(child), "%s/%s", path, entry.name);
        if (written < 0 || static_cast<size_t>(written) >= sizeof(child))
        {
            result = false;
            break;
        }
        if (!XboxRemoveAll(child))
        {
            result = false;
            break;
        }
    }
    LceXboxCloseDir(&directory);
    if (!result)
        return false;
    return LceXboxRemoveDirectoryA(path) != 0;
}
