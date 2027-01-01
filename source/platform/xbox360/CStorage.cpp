#include "platform/xbox360/CStorage.hpp"
#include "platform/xbox360/FileApi.hpp"
#include "platform/xbox360/FileSystem.hpp"

#include <cstdlib>
#include <cstring>
#include <cstdio>
#include <algorithm>
#include <cwchar>

static char g_xboxSavePath[512] = "save.dat";
static void* g_xboxSaveData = nullptr;
static unsigned int g_xboxSaveSize = 0;
static unsigned int g_xboxSaveCapacity = 0;
static wchar_t g_xboxSaveTitle[128] = L"Saved World";
static SAVE_DETAILS g_xboxSaveDetails = {};
static SAVE_INFO g_xboxSaveInfo = {};
static bool g_xboxSavesInfoAvailable = false;
static unsigned char* g_xboxDefaultImage = nullptr;
static unsigned int g_xboxDefaultImageSize = 0;
static unsigned char* g_xboxDefaultThumbnail = nullptr;
static unsigned int g_xboxDefaultThumbnailSize = 0;
static unsigned char* g_xboxSaveImage = nullptr;
static unsigned int g_xboxSaveImageSize = 0;
static unsigned char* g_xboxSaveThumbnail = nullptr;
static unsigned int g_xboxSaveThumbnailSize = 0;

C4JStorage* gStorage = new CStorage();

CStorage::CStorage()
{}

CStorage::~CStorage()
{
    ResetSaveData();
    ClearSavesInfo();
    std::free(g_xboxDefaultImage);
    std::free(g_xboxDefaultThumbnail);
    std::free(g_xboxSaveImage);
    std::free(g_xboxSaveThumbnail);
    g_xboxDefaultImage = nullptr;
    g_xboxDefaultThumbnail = nullptr;
    g_xboxSaveImage = nullptr;
    g_xboxSaveThumbnail = nullptr;
}

void CStorage::Tick()
{}


static std::vector<CONTENT_DATA> g_xboxInstalledPacks;

namespace
{
bool ListXboxFilesRecursive(const std::string& folder, const std::string& prefix, unsigned int depth,
                            std::vector<std::string>& paths, std::vector<unsigned long long>& sizes)
{
    if (depth > 32)
        return false;

    int directory = 0;
    if (!LceXboxOpenDir(folder.c_str(), &directory))
        return false;

    bool success = true;
    FSDirEntry entry;
    while (LceXboxReadDir(&directory, &entry))
    {
        if (std::strcmp(entry.name, ".") == 0 || std::strcmp(entry.name, "..") == 0)
            continue;

        const std::string relative = prefix.empty() ? entry.name : prefix + "/" + entry.name;
        const std::string fullPath = folder + "/" + entry.name;
        if (relative.size() >= 512 || fullPath.size() >= 512)
        {
            success = false;
            break;
        }

        if (entry.isDirectory)
        {
            if (!ListXboxFilesRecursive(fullPath, relative, depth + 1, paths, sizes))
            {
                success = false;
                break;
            }
        }
        else
        {
            paths.push_back(relative);
            sizes.push_back(static_cast<unsigned long long>(entry.size));
        }
    }

    LceXboxCloseDir(&directory);
    return success;
}
}

void CStorage::Init(unsigned int, const wchar_t*, const char* fileName, int, SavingMessageCallback, void*, const char*, bool* noSpaceForSaveQuota)
{
    if (noSpaceForSaveQuota != nullptr)
        *noSpaceForSaveQuota = false;

    if (fileName != nullptr && fileName[0] != '\0')
    {
        const size_t length = std::strlen(fileName);
        if (length >= sizeof(g_xboxSavePath))
            return;
        std::memcpy(g_xboxSavePath, fileName, length + 1);
    }
}

void CStorage::SetGameSaveFolderTitle(const wchar_t* title)
{
    if (title)
    {
        // Keep a simple local save path; real title-specific folders are future work.
    }
}

void CStorage::SetSaveCacheFolderTitle(const wchar_t*)
{}

void CStorage::SetOptionsFolderTitle(const wchar_t*)
{}

void CStorage::SetCorruptSaveName(const wchar_t*)
{}

void CStorage::SetGameSaveFolderPrefix(const char*)
{}

void CStorage::SetMaxSaves(int)
{}

void CStorage::SetDefaultImages(unsigned char*, unsigned int, unsigned char* image, unsigned int imageSize,
                                unsigned char* thumbnail, unsigned int thumbnailSize)
{
    unsigned char* newImage = nullptr;
    if (image != nullptr && imageSize != 0)
    {
        newImage = static_cast<unsigned char*>(std::malloc(imageSize));
        if (newImage != nullptr)
            std::memcpy(newImage, image, imageSize);
    }

    unsigned char* newThumbnail = nullptr;
    if (thumbnail != nullptr && thumbnailSize != 0)
    {
        newThumbnail = static_cast<unsigned char*>(std::malloc(thumbnailSize));
        if (newThumbnail != nullptr)
            std::memcpy(newThumbnail, thumbnail, thumbnailSize);
    }

    std::free(g_xboxDefaultImage);
    std::free(g_xboxDefaultThumbnail);
    g_xboxDefaultImage = newImage;
    g_xboxDefaultImageSize = newImage != nullptr ? imageSize : 0;
    g_xboxDefaultThumbnail = newThumbnail;
    g_xboxDefaultThumbnailSize = newThumbnail != nullptr ? thumbnailSize : 0;
}

void CStorage::SetIncompleteSaveCallback(IncompleteSaveCallback, void*)
{}

void CStorage::SetSaveDisabled(bool)
{}

unsigned char CStorage::GetSaveDisabled()
{ return {}; }

void CStorage::ResetSaveData()
{
    if (g_xboxSaveData != nullptr)
        std::free(g_xboxSaveData);
    g_xboxSaveData = nullptr;
    g_xboxSaveSize = 0;
    g_xboxSaveCapacity = 0;
}

int CStorage::DoesSaveExist(bool* exists)
{
    if (exists == nullptr)
        return 0;
    size_t fileSize = 0;
    const xbox360::Result result = XboxFileSystemServiceInstance().ReadFile(g_xboxSavePath, nullptr, 0, fileSize);
    *exists = result.Succeeded() || result.status == xbox360::Status::NoSpace;
    return 1;
}

int CStorage::EnoughSpaceForAMinSaveGame()
{ return 1; }

C4JStorage::ESaveGameState CStorage::GetSaveState()
{ return C4JStorage::ESaveGame_Idle; }

int CStorage::GetSavesInfo(int, SavesInfoCallback callback, void* context, const char*)
{
    std::memset(&g_xboxSaveDetails, 0, sizeof(g_xboxSaveDetails));
    std::memset(&g_xboxSaveInfo, 0, sizeof(g_xboxSaveInfo));
    g_xboxSaveDetails.saves = &g_xboxSaveInfo;

    size_t fileSize = 0;
    const xbox360::Result result = XboxFileSystemServiceInstance().ReadFile(
        g_xboxSavePath, nullptr, 0, fileSize);
    if (result.Succeeded() || result.status == xbox360::Status::NoSpace)
    {
        std::strncpy(g_xboxSaveInfo.filename, "world", sizeof(g_xboxSaveInfo.filename) - 1);
        std::wcsncpy(g_xboxSaveInfo.title, g_xboxSaveTitle,
                     sizeof(g_xboxSaveInfo.title) / sizeof(g_xboxSaveInfo.title[0]) - 1);
        g_xboxSaveInfo.modifiedTime = 0;
        g_xboxSaveInfo.thumbnail = g_xboxSaveThumbnail != nullptr
                                       ? g_xboxSaveThumbnail
                                       : g_xboxDefaultThumbnail;
        g_xboxSaveInfo.thumbnailSize = g_xboxSaveThumbnail != nullptr
                                           ? g_xboxSaveThumbnailSize
                                           : g_xboxDefaultThumbnailSize;
        g_xboxSaveInfo.nandSize = static_cast<unsigned int>(
            std::min(fileSize, static_cast<size_t>(0xFFFFFFFFu)));
        g_xboxSaveDetails.count = 1;
        g_xboxSaveDetails.nandSize = static_cast<int>(
            std::min(fileSize, static_cast<size_t>(0x7FFFFFFFu)));
    }

    g_xboxSavesInfoAvailable = true;
    if (callback != nullptr)
        callback(context, &g_xboxSaveDetails, true);
    return 0;
}

SAVE_DETAILS* CStorage::ReturnSavesInfo()
{
    return g_xboxSavesInfoAvailable ? &g_xboxSaveDetails : nullptr;
}

void CStorage::ClearSavesInfo()
{
    g_xboxSavesInfoAvailable = false;
    std::memset(&g_xboxSaveDetails, 0, sizeof(g_xboxSaveDetails));
    std::memset(&g_xboxSaveInfo, 0, sizeof(g_xboxSaveInfo));
}

C4JStorage::ESaveGameState CStorage::LoadSaveDataThumbnail(
    SAVE_INFO* info, int (*callback)(void*, unsigned char*, unsigned int), void* context)
{
    if (info == nullptr)
        return C4JStorage::ESaveGame_Idle;
    if (callback != nullptr)
        callback(context, info->thumbnail, info->thumbnailSize);
    return C4JStorage::ESaveGame_GetThumbnail;
}

C4JStorage::ESaveGameState CStorage::LoadSaveData(SAVE_INFO*, LoadCallback callback, void* param)
{
    xbox360::XboxFileSystemService& files = XboxFileSystemServiceInstance();
    size_t requiredSize = 0;
    const xbox360::Result query = files.ReadFile(g_xboxSavePath, nullptr, 0, requiredSize);
    if (!query.Succeeded() && query.status != xbox360::Status::NoSpace)
    {
        if (callback != nullptr)
            callback(param, true, true);
        return C4JStorage::ESaveGame_LoadFailed;
    }
    if (requiredSize > SAVE_DATA_QUOTA || requiredSize > 0xFFFFFFFFu)
    {
        if (callback != nullptr)
            callback(param, true, true);
        return C4JStorage::ESaveGame_LoadFailed;
    }

    void* replacement = std::malloc(requiredSize != 0 ? requiredSize : 1);
    if (replacement == nullptr)
    {
        if (callback != nullptr)
            callback(param, true, true);
        return C4JStorage::ESaveGame_LoadFailed;
    }

    size_t bytesRead = 0;
    const xbox360::Result read = files.ReadFile(g_xboxSavePath, replacement, requiredSize, bytesRead);
    if (!read.Succeeded() || bytesRead != requiredSize)
    {
        std::free(replacement);
        if (callback != nullptr)
            callback(param, true, true);
        return C4JStorage::ESaveGame_LoadFailed;
    }

    if (g_xboxSaveData != nullptr)
        std::free(g_xboxSaveData);
    g_xboxSaveData = replacement;
    g_xboxSaveSize = static_cast<unsigned int>(requiredSize);
    g_xboxSaveCapacity = g_xboxSaveSize;
    if (callback != nullptr)
        callback(param, false, true);
    return C4JStorage::ESaveGame_LoadComplete;
}

int CStorage::GetSaveSize()
{ return static_cast<int>(g_xboxSaveSize); }

void CStorage::GetSaveData(void* destination, unsigned int* size)
{
    if (size == nullptr)
        return;
    if (destination != nullptr && g_xboxSaveData != nullptr)
    {
        std::memcpy(destination, g_xboxSaveData, g_xboxSaveSize);
        *size = g_xboxSaveSize;
    }
    else
    {
        *size = 0;
    }
}

int CStorage::GetSaveUniqueNumber(int* number)
{
    if (number != nullptr)
        *number = 0;
    return 1;
}

int CStorage::GetSaveUniqueFilename(char*)
{
    return 0;
}

void CStorage::SetSaveUniqueFilename(char*)
{}

int CStorage::GetSaveUniqueFileDir(char*)
{
    return 0;
}

void CStorage::SetSaveTitle(const wchar_t* title)
{
    if (title == nullptr)
        return;
    std::wcsncpy(g_xboxSaveTitle, title, sizeof(g_xboxSaveTitle) / sizeof(g_xboxSaveTitle[0]) - 1);
    g_xboxSaveTitle[sizeof(g_xboxSaveTitle) / sizeof(g_xboxSaveTitle[0]) - 1] = L'\0';
}

void* CStorage::AllocateSaveData(unsigned int size)
{
    ResetSaveData();
    if (size == 0 || size > SAVE_DATA_QUOTA)
        return nullptr;
    g_xboxSaveData = std::malloc(size);
    if (g_xboxSaveData == nullptr)
        return nullptr;
    g_xboxSaveSize = size;
    g_xboxSaveCapacity = size;
    return g_xboxSaveData;
}

void CStorage::SetSaveDataSize(unsigned int size)
{
    if (size <= g_xboxSaveCapacity)
        g_xboxSaveSize = size;
}

void CStorage::GetDefaultSaveImage(unsigned char** data, unsigned int* size)
{
    if (data != nullptr)
        *data = g_xboxDefaultImage;
    if (size != nullptr)
        *size = g_xboxDefaultImageSize;
}

void CStorage::GetDefaultSaveThumbnail(unsigned char** data, unsigned int* size)
{
    if (data != nullptr)
        *data = g_xboxDefaultThumbnail;
    if (size != nullptr)
        *size = g_xboxDefaultThumbnailSize;
}

void CStorage::SetSaveImages(unsigned char* image, unsigned int imageSize, unsigned char* thumbnail,
                             unsigned int thumbnailSize, unsigned char*, unsigned int)
{
    unsigned char* newImage = nullptr;
    if (image != nullptr && imageSize != 0)
    {
        newImage = static_cast<unsigned char*>(std::malloc(imageSize));
        if (newImage != nullptr)
            std::memcpy(newImage, image, imageSize);
    }

    unsigned char* newThumbnail = nullptr;
    if (thumbnail != nullptr && thumbnailSize != 0)
    {
        newThumbnail = static_cast<unsigned char*>(std::malloc(thumbnailSize));
        if (newThumbnail != nullptr)
            std::memcpy(newThumbnail, thumbnail, thumbnailSize);
    }

    std::free(g_xboxSaveImage);
    std::free(g_xboxSaveThumbnail);
    g_xboxSaveImage = newImage;
    g_xboxSaveImageSize = newImage != nullptr ? imageSize : 0;
    g_xboxSaveThumbnail = newThumbnail;
    g_xboxSaveThumbnailSize = newThumbnail != nullptr ? thumbnailSize : 0;
}

C4JStorage::ESaveGameState CStorage::SaveSaveData(SaveCallback callback, void* param)
{
    if ((g_xboxSaveData == nullptr && g_xboxSaveSize != 0)
        || g_xboxSaveSize > g_xboxSaveCapacity || g_xboxSaveSize > SAVE_DATA_QUOTA)
        return C4JStorage::ESaveGame_SaveFailed;

    const xbox360::Result result = XboxFileSystemServiceInstance().WriteFileAtomic(
        g_xboxSavePath, g_xboxSaveData, g_xboxSaveSize);
    if (!result.Succeeded())
        return C4JStorage::ESaveGame_SaveFailed;
    if (callback != nullptr)
        callback(param, true);
    return C4JStorage::ESaveGame_SaveComplete;
}

void CStorage::ContinueIncompleteOperation()
{}

void CStorage::CancelIncompleteOperation()
{}

C4JStorage::ESaveGameState CStorage::DeleteSaveData(SAVE_INFO*, SaveCallback callback, void* context)
{
    const xbox360::Result result = XboxFileSystemServiceInstance().RemoveFile(g_xboxSavePath);
    const bool success = result.Succeeded();
    if (success)
    {
        ResetSaveData();
        ClearSavesInfo();
    }
    if (callback != nullptr)
        callback(context, success);
    return success ? C4JStorage::ESaveGame_DeleteComplete : C4JStorage::ESaveGame_DeleteFailed;
}

C4JStorage::ESaveGameState CStorage::CopySaveData(SAVE_INFO*, CopyCallback, CopyProgressCallback, void*)
{ return {}; }

C4JStorage::ESaveGameState CStorage::RenameSaveData(int, wchar_t*, SaveCallback, void*)
{ return {}; }

void CStorage::GetSaveImage(unsigned char** data, int* size)
{
    if (data != nullptr)
        *data = g_xboxSaveImage;
    if (size != nullptr)
        *size = static_cast<int>(g_xboxSaveImageSize);
}

void CStorage::GetSaveThumbnail(unsigned char** data, int* size)
{
    if (data != nullptr)
        *data = g_xboxSaveThumbnail;
    if (size != nullptr)
        *size = static_cast<int>(g_xboxSaveThumbnailSize);
}

void CStorage::InitialiseProfileData(unsigned short, unsigned int, unsigned int, unsigned int*, int, unsigned int*)
{}

int CStorage::SetDefaultOptionsCallback(DefaultOptionsCallback, void*)
{ return {}; }

void CStorage::SetOptionsDataCallback(OptionsDataCallback, void*)
{}

int CStorage::SetOldProfileVersionCallback(OldProfileVersionCallback, void*)
{ return {}; }

C4JStorage::PROFILESETTINGS* CStorage::GetDashboardProfileSettings(int)
{ return {}; }

unsigned char* CStorage::GetGameDefinedProfileData(int)
{ return {}; }

void CStorage::ReadFromProfile(int, int)
{}

void CStorage::WriteToProfile(int, bool, bool)
{}

void CStorage::DeleteOptionsData(int)
{}

void CStorage::ForceQueuedProfileWrites(int)
{}

int CStorage::IsOptionsWriteInProgressOrPending(int)
{ return {}; }

void CStorage::InitialiseGenericData()
{}

int CStorage::ReadFromGenericData(int, const std::wstring&, void**, unsigned int*, GenericDataCallback, void*)
{ return {}; }

int CStorage::WriteToGenericData(int, const std::wstring&, void*, unsigned int, GenericDataCallback, void*)
{ return {}; }

void CStorage::DeleteGenericData(int, const std::wstring&)
{}

int CStorage::GetSaveDeviceSelected(unsigned int)
{ return {}; }

int CStorage::ReadTMSFile(int, C4JStorage::eGlobalStorage, C4JStorage::eTMS_FileType, wchar_t*, unsigned char**, unsigned int*, int (*)(void*, wchar_t*, int, bool, C4JStorage::eTMS_FileType), void*, int)
{ return {}; }

int CStorage::WriteTMSFile(int, C4JStorage::eGlobalStorage, wchar_t*, unsigned char*, unsigned int)
{ return {}; }

int CStorage::DeleteTMSFile(int, C4JStorage::eGlobalStorage, wchar_t*)
{ return {}; }

void CStorage::SetOpenDirFn(DirectoryOpenCallback)
{}

void CStorage::SetReadDirFn(DirectoryReadCallback)
{}

void CStorage::SetCloseDirFn(DirectoryCloseCallback)
{}

void CStorage::SetDLCPackageRoot(const char*)
{}

int CStorage::GetInstalledDLC(int, InstalledDLCCallback, void*)
{ return {}; }

intptr_t CStorage::GetDLC(unsigned int)
{ return {}; }

int CStorage::MountInstalledDLC(int, unsigned int, DLCMountCallback, void*, const char*)
{ return {}; }

int CStorage::UnmountInstalledDLC(const char*)
{ return {}; }

int CStorage::GetMountedDLCFileList(const char*, std::vector<std::string>&)
{ return {}; }

int CStorage::GetMountedDLCIndex()
{ return {}; }

std::string CStorage::GetMountedPath(std::string)
{ return {}; }

std::string CStorage::GetPacksFolder()
{ return {}; }

std::string CStorage::GetPackCacheFolder()
{ return {}; }

int CStorage::AddInstalledPack(const char* path, const char* name)
{
    if (path == nullptr || path[0] == '\0')
        return -1;
    const size_t index = g_xboxInstalledPacks.size();
    AddPack(path, static_cast<unsigned char>(EPackSource_Server), name);
    return g_xboxInstalledPacks.size() > index ? static_cast<int>(index) : -1;
}

void CStorage::ForgetServerPacks()
{
    g_xboxInstalledPacks.erase(
        std::remove_if(g_xboxInstalledPacks.begin(), g_xboxInstalledPacks.end(),
                       [](const CONTENT_DATA& pack) { return pack.source == EPackSource_Server; }),
        g_xboxInstalledPacks.end());
    for (size_t index = 0; index < g_xboxInstalledPacks.size(); ++index)
        g_xboxInstalledPacks[index].index = static_cast<int>(index);
}

bool CStorage::ListFiles(const std::string& root, std::vector<std::string>& paths,
                         std::vector<unsigned long long>& sizes)
{
    paths.clear();
    sizes.clear();
    if (root.empty() || !ListXboxFilesRecursive(root, std::string(), 0, paths, sizes))
    {
        paths.clear();
        sizes.clear();
        return false;
    }
    return true;
}

bool CStorage::DeletePath(const std::string& path)
{
    return !path.empty() && XboxRemoveAll(path.c_str());
}

bool CStorage::RenamePath(const std::string& from, const std::string& to)
{
    return !from.empty() && !to.empty() && XboxRename(from.c_str(), to.c_str());
}

bool CStorage::CreateDirectories(const std::string& path)
{
    return !path.empty() && XboxFileSystemServiceInstance().CreateDirectories(path.c_str()).Succeeded();
}

void CStorage::DisplaySavingMessages()
{}

void CStorage::Init(SavingMessageCallback, void*, const char*)
{}

void CStorage::MakeCRCTable()
{}

unsigned int CStorage::UpdateCRC(unsigned int, unsigned char*, int)
{ return {}; }

unsigned int CStorage::CRC(unsigned char*, int)
{ return {}; }

void CStorage::ClearProfileWriteTimer(int)
{}

void CStorage::SetOptionsIcon(unsigned char*, unsigned int)
{}

std::string CStorage::GetOptionsFilename(int)
{ return {}; }

unsigned int CStorage::SaveOptionsThreadProc(int)
{ return {}; }

unsigned int CStorage::LoadOptionsThreadProc(int)
{ return {}; }

void CStorage::CheckForProfileUpdatesRequired()
{}

void CStorage::ProcessOptionsUpdate()
{}

void CStorage::TickOptions()
{}

int CStorage::IsOptionsWriteInProgress()
{ return {}; }

void CStorage::DeleteOptionsFile(int)
{}

int CStorage::saveInfoSortfn(const void*, const void*)
{ return {}; }

unsigned int CStorage::GetSavesInfoThreadProc()
{ return {}; }

unsigned int CStorage::LoadGameThreadProc()
{ return {}; }

void CStorage::CreateSaveUniqueName()
{}

void CStorage::AddTextFieldToPNG(unsigned char*, unsigned int, unsigned char*, unsigned int, unsigned int)
{}

unsigned int CStorage::SaveGameThreadProc()
{ return {}; }

unsigned int CStorage::DeleteGameThreadProc()
{ return {}; }

unsigned int CStorage::CopyGameThreadProc()
{ return {}; }

unsigned int CStorage::RenameGameThreadProc()
{ return {}; }

void CStorage::InitSaveGame(unsigned int, const wchar_t*, const char*, int, bool*)
{}

void CStorage::SetDefaultImages(unsigned char*, unsigned int, unsigned char*, unsigned int)
{}

void CStorage::TickSaveGame()
{}

void CStorage::AddInstalled(CONTENT_DATA&)
{}

void CStorage::AddPack(const std::string& path, unsigned char source, const char* label)
{
    if (path.empty() || path.size() >= sizeof(CONTENT_DATA::path))
        return;

    CONTENT_DATA entry;
    std::memset(&entry, 0, sizeof(entry));
    entry.state = 1;
    entry.source = source;
    entry.index = static_cast<int>(g_xboxInstalledPacks.size());
    std::memcpy(entry.path, path.c_str(), path.size() + 1);
    if (label != nullptr)
        std::strncpy(entry.name, label, sizeof(entry.name) - 1);
    g_xboxInstalledPacks.push_back(entry);
}

unsigned int CStorage::EnumerateLocalDLCPackages()
{ return {}; }

void CStorage::MountInstalledContent()
{}

void CStorage::DLCOnCreate()
{}

void CStorage::TickDLC()
{}

unsigned int CStorage::LoadGenericDataThreadProc(int)
{ return {}; }

unsigned int CStorage::SaveGenericDataThreadProc(int)
{ return {}; }

void CStorage::GenericDataTick()
{}

unsigned int CStorage::GetOptionsIconSize()
{ return {}; }

unsigned char* CStorage::GetOptionsIconData()
{ return {}; }


void C4JStorage::SetSaveDeviceSelected(unsigned int, bool)
{
}
