#ifndef PLATFORM_XBOX360_FILESYSTEM_HPP
#define PLATFORM_XBOX360_FILESYSTEM_HPP

#include "platform/xbox360/FileApi.hpp"
#include "platform/xbox360/Xbox360FileSystem.hpp"

// Shared filesystem operations used by the game layer. These use the
// XboxFileSystemService for directory creation and file removal.
xbox360::XboxFileSystemService& XboxFileSystemServiceInstance();
bool XboxRemoveAll(const char* path);
bool XboxRename(const char* from, const char* to);
bool XboxCreateDirectories(const char* path);

#endif
