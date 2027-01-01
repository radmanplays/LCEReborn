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
static bool g_xboxSaveDisabled = false;
static int g_xboxMaxSaves = 1;
static char g_xboxSaveUniqueFilename[128] = "world";
static char g_xboxGameSaveFolderPrefix[128] = {};
static wchar_t g_xboxGameSaveFolderTitle[128] = {};
static wchar_t g_xboxSaveCacheFolderTitle[128] = {};
static wchar_t g_xboxOptionsFolderTitle[128] = {};
static wchar_t g_xboxCorruptSaveName[128] = {};
static C4JStorage::IncompleteSaveCallback g_xboxIncompleteSaveCallback = nullptr;
static void* g_xboxIncompleteSaveContext = nullptr;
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
static unsigned short g_xboxProfileVersion = 0;
static unsigned int g_xboxProfileStride = 0;
static unsigned int g_xboxProfileCount = 0;
static unsigned int* g_xboxProfileDataSizes = nullptr;
static unsigned char* g_xboxGameProfileData = nullptr;
static C4JStorage::PROFILESETTINGS g_xboxDashboardProfileSettings[4] = {};
static C4JStorage::DefaultOptionsCallback g_xboxDefaultOptionsCallback = nullptr;
static void* g_xboxDefaultOptionsContext = nullptr;
static C4JStorage::OptionsDataCallback g_xboxOptionsDataCallback = nullptr;
static void* g_xboxOptionsDataContext = nullptr;
static C4JStorage::OldProfileVersionCallback g_xboxOldProfileVersionCallback = nullptr;
static void* g_xboxOldProfileVersionContext = nullptr;
static unsigned char* g_xboxOptionsIcon = nullptr;
static unsigned int g_xboxOptionsIconSize = 0;
static int g_xboxGenericOperation = 0;
static int g_xboxGenericSlot = 0;
static std::string g_xboxGenericPath;
static void** g_xboxGenericReadData = nullptr;
static unsigned int* g_xboxGenericReadSize = nullptr;
static unsigned char* g_xboxGenericWriteData = nullptr;
static unsigned int g_xboxGenericWriteSize = 0;
static C4JStorage::GenericDataCallback g_xboxGenericCallback = nullptr;
static void* g_xboxGenericContext = nullptr;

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
    std::free(g_xboxGameProfileData);
    g_xboxGameProfileData = nullptr;
    g_xboxProfileStride = 0;
    g_xboxProfileCount = 0;
    g_xboxProfileDataSizes = nullptr;
    std::free(g_xboxOptionsIcon);
    g_xboxOptionsIcon = nullptr;
    g_xboxOptionsIconSize = 0;
    g_xboxIncompleteSaveCallback = nullptr;
    g_xboxIncompleteSaveContext = nullptr;
}

void CStorage::Tick()
{
    GenericDataTick();
}

static std::vector<CONTENT_DATA> g_xboxInstalledPacks;

namespace
{
std::string XboxOptionsPath(int profile)
{
    std::string root(g_xboxSavePath);
    const size_t separator = root.find_last_of("/\\");
    if (separator == std::string::npos)
        root.clear();
    else
        root.resize(separator + 1);

    char name[32] = {};
    std::snprintf(name, sizeof(name), "options_%d.dat", profile);
    return root + name;
}

void NotifyOptionsData(int profile, C4JStorage::eOptionsCallback status)
{
    if (g_xboxOptionsDataCallback != nullptr)
        g_xboxOptionsDataCallback(g_xboxOptionsDataContext, profile, 0, status);
}

void NotifyDefaultOptions(int profile)
{
    if (g_xboxDefaultOptionsCallback != nullptr)
        g_xboxDefaultOptionsCallback(g_xboxDefaultOptionsContext,
                                     &g_xboxDashboardProfileSettings[profile], profile);
}

std::string XboxGenericPath(int slot, const std::wstring& name)
{
    if (slot < 0 || slot >= 4 || name.empty() || name.size() > 80
        || name == L"." || name == L"..")
        return std::string();

    std::string safeName;
    safeName.reserve(name.size());
    for (size_t index = 0; index < name.size(); ++index)
    {
        const wchar_t character = name[index];
        const bool alpha = (character >= L'a' && character <= L'z')
                           || (character >= L'A' && character <= L'Z');
        const bool digit = character >= L'0' && character <= L'9';
        if (!alpha && !digit && character != L'_' && character != L'-' && character != L'.')
            return std::string();
        safeName.push_back(static_cast<char>(character));
    }

    std::string root(g_xboxSavePath);
    const size_t separator = root.find_last_of("/\\");
    if (separator == std::string::npos)
        root.clear();
    else
        root.resize(separator + 1);

    char fileName[160] = {};
    std::snprintf(fileName, sizeof(fileName), "generic_%d_%s.dat", slot, safeName.c_str());
    const std::string path = root + fileName;
    return path.size() < 512 ? path : std::string();
}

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
    if (title == nullptr)
        return;
    std::wcsncpy(g_xboxGameSaveFolderTitle, title,
                 sizeof(g_xboxGameSaveFolderTitle) / sizeof(g_xboxGameSaveFolderTitle[0]) - 1);
    g_xboxGameSaveFolderTitle[127] = L'\0';
}

void CStorage::SetSaveCacheFolderTitle(const wchar_t* title)
{
    if (title == nullptr)
        return;
    std::wcsncpy(g_xboxSaveCacheFolderTitle, title,
                 sizeof(g_xboxSaveCacheFolderTitle) / sizeof(g_xboxSaveCacheFolderTitle[0]) - 1);
    g_xboxSaveCacheFolderTitle[127] = L'\0';
}

void CStorage::SetOptionsFolderTitle(const wchar_t* title)
{
    if (title == nullptr)
        return;
    std::wcsncpy(g_xboxOptionsFolderTitle, title,
                 sizeof(g_xboxOptionsFolderTitle) / sizeof(g_xboxOptionsFolderTitle[0]) - 1);
    g_xboxOptionsFolderTitle[127] = L'\0';
}

void CStorage::SetCorruptSaveName(const wchar_t* title)
{
    if (title == nullptr)
        return;
    std::wcsncpy(g_xboxCorruptSaveName, title,
                 sizeof(g_xboxCorruptSaveName) / sizeof(g_xboxCorruptSaveName[0]) - 1);
    g_xboxCorruptSaveName[127] = L'\0';
}

void CStorage::SetGameSaveFolderPrefix(const char* prefix)
{
    if (prefix == nullptr)
        return;
    std::strncpy(g_xboxGameSaveFolderPrefix, prefix, sizeof(g_xboxGameSaveFolderPrefix) - 1);
    g_xboxGameSaveFolderPrefix[sizeof(g_xboxGameSaveFolderPrefix) - 1] = '\0';
}

void CStorage::SetMaxSaves(int maxSaves)
{
    g_xboxMaxSaves = maxSaves > 0 ? maxSaves : 1;
}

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

void CStorage::SetIncompleteSaveCallback(IncompleteSaveCallback callback, void* context)
{
    g_xboxIncompleteSaveCallback = callback;
    g_xboxIncompleteSaveContext = context;
}

void CStorage::SetSaveDisabled(bool disabled)
{
    g_xboxSaveDisabled = disabled;
}

unsigned char CStorage::GetSaveDisabled()
{
    return g_xboxSaveDisabled ? 1 : 0;
}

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

int CStorage::GetSaveUniqueFilename(char* filename)
{
    if (filename == nullptr)
        return 0;
    std::memcpy(filename, g_xboxSaveUniqueFilename,
                std::strlen(g_xboxSaveUniqueFilename) + 1);
    return 1;
}

void CStorage::SetSaveUniqueFilename(char* filename)
{
    if (filename == nullptr)
        return;
    size_t length = 0;
    while (filename[length] != '\0' && length < sizeof(g_xboxSaveUniqueFilename) - 1)
    {
        const char value = filename[length];
        const bool alpha = (value >= 'a' && value <= 'z') || (value >= 'A' && value <= 'Z');
        const bool digit = value >= '0' && value <= '9';
        if (!alpha && !digit && value != '_' && value != '-')
            return;
        ++length;
    }
    if (length == 0 || filename[length] != '\0')
        return;
    std::memcpy(g_xboxSaveUniqueFilename, filename, length + 1);
}

int CStorage::GetSaveUniqueFileDir(char* filename)
{
    if (filename == nullptr)
        return 0;
    std::memcpy(filename, g_xboxSaveUniqueFilename,
                std::strlen(g_xboxSaveUniqueFilename) + 1);
    return 1;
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
    if (g_xboxSaveDisabled)
    {
        if (callback != nullptr)
            callback(param, false);
        return C4JStorage::ESaveGame_SaveFailed;
    }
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

C4JStorage::ESaveGameState CStorage::CopySaveData(SAVE_INFO*, CopyCallback callback,
                                                     CopyProgressCallback, void* context)
{
    if (callback != nullptr)
        callback(context, false, C4JStorage::ESaveGame_CopyFailed);
    return C4JStorage::ESaveGame_CopyFailed;
}

C4JStorage::ESaveGameState CStorage::RenameSaveData(int, wchar_t*, SaveCallback callback, void* context)
{
    if (callback != nullptr)
        callback(context, false);
    return C4JStorage::ESaveGame_RenameFailed;
}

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

void CStorage::InitialiseProfileData(unsigned short version, unsigned int profileCount,
                                     unsigned int, unsigned int*, int gameDataSize,
                                     unsigned int* gameDataSizes)
{
    if (gameDataSize < 0)
        gameDataSize = 0;
    const unsigned int boundedProfiles = profileCount > 4 ? 4 : profileCount;
    const unsigned int totalSize = static_cast<unsigned int>(gameDataSize);

    unsigned char* replacement = static_cast<unsigned char*>(
        std::calloc(totalSize != 0 ? totalSize : 1, 1));
    if (replacement == nullptr)
        return;

    std::free(g_xboxGameProfileData);
    g_xboxGameProfileData = replacement;
    g_xboxProfileVersion = version;
    g_xboxProfileCount = boundedProfiles;
    g_xboxProfileStride = boundedProfiles != 0 ? totalSize / boundedProfiles : 0;
    g_xboxProfileDataSizes = gameDataSizes;
    if (g_xboxProfileDataSizes != nullptr)
        *g_xboxProfileDataSizes = 0;

    for (unsigned int profile = 0; profile < 4; ++profile)
        std::memset(&g_xboxDashboardProfileSettings[profile], 0,
                    sizeof(g_xboxDashboardProfileSettings[profile]));
}

int CStorage::SetDefaultOptionsCallback(DefaultOptionsCallback callback, void* context)
{
    g_xboxDefaultOptionsCallback = callback;
    g_xboxDefaultOptionsContext = context;
    return 0;
}

void CStorage::SetOptionsDataCallback(OptionsDataCallback callback, void* context)
{
    g_xboxOptionsDataCallback = callback;
    g_xboxOptionsDataContext = context;
}

int CStorage::SetOldProfileVersionCallback(OldProfileVersionCallback callback, void* context)
{
    g_xboxOldProfileVersionCallback = callback;
    g_xboxOldProfileVersionContext = context;
    return 0;
}

C4JStorage::PROFILESETTINGS* CStorage::GetDashboardProfileSettings(int profile)
{
    if (profile < 0 || profile >= 4)
        return nullptr;
    return &g_xboxDashboardProfileSettings[profile];
}

unsigned char* CStorage::GetGameDefinedProfileData(int profile)
{
    if (profile < 0 || profile >= static_cast<int>(g_xboxProfileCount)
        || g_xboxGameProfileData == nullptr)
        return nullptr;
    return g_xboxGameProfileData + g_xboxProfileStride * static_cast<unsigned int>(profile);
}

void CStorage::ReadFromProfile(int profile, int)
{
    if (profile < 0 || profile >= static_cast<int>(g_xboxProfileCount)
        || g_xboxGameProfileData == nullptr)
        return;

    const std::string path = XboxOptionsPath(profile);
    size_t fileSize = 0;
    const xbox360::Result query = XboxFileSystemServiceInstance().ReadFile(
        path.c_str(), nullptr, 0, fileSize);
    if (!query.Succeeded() && query.status != xbox360::Status::NoSpace)
    {
        NotifyDefaultOptions(profile);
        NotifyOptionsData(profile, C4JStorage::eOptions_Callback_Read_Fail);
        return;
    }

    if (fileSize < sizeof(unsigned short)
        || fileSize > static_cast<size_t>(g_xboxProfileStride) + 1024u * 1024u)
    {
        NotifyOptionsData(profile, C4JStorage::eOptions_Callback_Read_Corrupt);
        return;
    }

    std::vector<unsigned char> contents(fileSize);
    size_t bytesRead = 0;
    const xbox360::Result read = XboxFileSystemServiceInstance().ReadFile(
        path.c_str(), contents.data(), contents.size(), bytesRead);
    if (!read.Succeeded() || bytesRead != fileSize)
    {
        NotifyOptionsData(profile, C4JStorage::eOptions_Callback_Read_Corrupt);
        return;
    }

    unsigned short storedVersion = 0;
    std::memcpy(&storedVersion, contents.data(), sizeof(storedVersion));
    const size_t available = contents.size() - sizeof(storedVersion);
    if (storedVersion == g_xboxProfileVersion && available < g_xboxProfileStride)
    {
        NotifyOptionsData(profile, C4JStorage::eOptions_Callback_Read_Corrupt);
        return;
    }
    if (storedVersion != g_xboxProfileVersion && g_xboxOldProfileVersionCallback == nullptr)
    {
        NotifyOptionsData(profile, C4JStorage::eOptions_Callback_Read_Fail);
        return;
    }

    unsigned char* destination = GetGameDefinedProfileData(profile);
    if (destination == nullptr)
    {
        NotifyOptionsData(profile, C4JStorage::eOptions_Callback_Read_Fail);
        return;
    }
    std::memset(destination, 0, g_xboxProfileStride);
    std::memcpy(destination, contents.data() + sizeof(storedVersion),
                std::min(available, static_cast<size_t>(g_xboxProfileStride)));

    if (storedVersion != g_xboxProfileVersion)
        g_xboxOldProfileVersionCallback(g_xboxOldProfileVersionContext, destination,
                                        storedVersion, profile);

    if (g_xboxProfileDataSizes != nullptr)
        *g_xboxProfileDataSizes |= 1u << profile;
    NotifyOptionsData(profile, C4JStorage::eOptions_Callback_Read);
}

void CStorage::WriteToProfile(int profile, bool write, bool)
{
    if (!write || profile < 0 || profile >= static_cast<int>(g_xboxProfileCount)
        || g_xboxGameProfileData == nullptr)
        return;

    const size_t byteCount = sizeof(g_xboxProfileVersion) + g_xboxProfileStride;
    std::vector<unsigned char> contents(byteCount);
    std::memcpy(contents.data(), &g_xboxProfileVersion, sizeof(g_xboxProfileVersion));
    const unsigned char* source = GetGameDefinedProfileData(profile);
    if (source == nullptr)
    {
        NotifyOptionsData(profile, C4JStorage::eOptions_Callback_Write_Fail);
        return;
    }
    if (g_xboxProfileStride != 0)
        std::memcpy(contents.data() + sizeof(g_xboxProfileVersion), source, g_xboxProfileStride);

    const std::string path = XboxOptionsPath(profile);
    const xbox360::Result result = XboxFileSystemServiceInstance().WriteFileAtomic(
        path.c_str(), contents.data(), contents.size());
    NotifyOptionsData(profile, result.Succeeded() ? C4JStorage::eOptions_Callback_Write
                                                   : C4JStorage::eOptions_Callback_Write_Fail);
}

void CStorage::DeleteOptionsData(int profile)
{
    if (profile < 0 || profile >= static_cast<int>(g_xboxProfileCount))
        return;
    const std::string path = XboxOptionsPath(profile);
    const xbox360::Result result = XboxFileSystemServiceInstance().RemoveFile(path.c_str());
    if (result.Succeeded())
        NotifyOptionsData(profile, C4JStorage::eOptions_Callback_Read_CorruptDeleted);
}

void CStorage::ForceQueuedProfileWrites(int)
{}

int CStorage::IsOptionsWriteInProgressOrPending(int)
{
    return 0;
}

void CStorage::InitialiseGenericData()
{
    std::free(g_xboxGenericWriteData);
    g_xboxGenericWriteData = nullptr;
    g_xboxGenericWriteSize = 0;
    g_xboxGenericOperation = 0;
    g_xboxGenericSlot = 0;
    g_xboxGenericPath.clear();
    g_xboxGenericReadData = nullptr;
    g_xboxGenericReadSize = nullptr;
    g_xboxGenericCallback = nullptr;
    g_xboxGenericContext = nullptr;
}

int CStorage::ReadFromGenericData(int slot, const std::wstring& name, void** data,
                                  unsigned int* size, GenericDataCallback callback, void* context)
{
    if (g_xboxGenericOperation != 0 || data == nullptr || size == nullptr)
        return 0;
    const std::string path = XboxGenericPath(slot, name);
    if (path.empty())
        return 0;

    *data = nullptr;
    *size = 0;
    g_xboxGenericOperation = 1;
    g_xboxGenericSlot = slot;
    g_xboxGenericPath = path;
    g_xboxGenericReadData = data;
    g_xboxGenericReadSize = size;
    g_xboxGenericCallback = callback;
    g_xboxGenericContext = context;
    return 1;
}

int CStorage::WriteToGenericData(int slot, const std::wstring& name, void* data, unsigned int size,
                                 GenericDataCallback callback, void* context)
{
    if (g_xboxGenericOperation != 0 || data == nullptr || size == 0)
        return 0;
    const std::string path = XboxGenericPath(slot, name);
    if (path.empty())
        return 0;

    unsigned char* copy = static_cast<unsigned char*>(std::malloc(size));
    if (copy == nullptr)
        return 0;
    std::memcpy(copy, data, size);

    g_xboxGenericOperation = 2;
    g_xboxGenericSlot = slot;
    g_xboxGenericPath = path;
    g_xboxGenericWriteData = copy;
    g_xboxGenericWriteSize = size;
    g_xboxGenericCallback = callback;
    g_xboxGenericContext = context;
    return 1;
}

void CStorage::DeleteGenericData(int slot, const std::wstring& name)
{
    const std::string path = XboxGenericPath(slot, name);
    if (path.empty())
        return;
    XboxFileSystemServiceInstance().RemoveFile(path.c_str());
}

void CStorage::GenericDataTick()
{
    if (g_xboxGenericOperation == 0)
        return;

    const int operation = g_xboxGenericOperation;
    const int slot = g_xboxGenericSlot;
    const std::string path = g_xboxGenericPath;
    void** outputData = g_xboxGenericReadData;
    unsigned int* outputSize = g_xboxGenericReadSize;
    unsigned char* writeData = g_xboxGenericWriteData;
    const unsigned int writeSize = g_xboxGenericWriteSize;
    GenericDataCallback callback = g_xboxGenericCallback;
    void* context = g_xboxGenericContext;

    g_xboxGenericOperation = 0;
    g_xboxGenericReadData = nullptr;
    g_xboxGenericReadSize = nullptr;
    g_xboxGenericWriteData = nullptr;
    g_xboxGenericWriteSize = 0;
    g_xboxGenericCallback = nullptr;
    g_xboxGenericContext = nullptr;
    g_xboxGenericPath.clear();

    int callbackStatus = 4;
    if (operation == 1)
    {
        size_t requiredSize = 0;
        const xbox360::Result query = XboxFileSystemServiceInstance().ReadFile(
            path.c_str(), nullptr, 0, requiredSize);
        if ((query.Succeeded() || query.status == xbox360::Status::NoSpace)
            && requiredSize <= 16u * 1024u * 1024u && outputData != nullptr && outputSize != nullptr)
        {
            void* resultData = std::malloc(requiredSize != 0 ? requiredSize : 1);
            size_t bytesRead = 0;
            if (resultData != nullptr)
            {
                const xbox360::Result read = XboxFileSystemServiceInstance().ReadFile(
                    path.c_str(), resultData, requiredSize, bytesRead);
                if (read.Succeeded() && bytesRead == requiredSize)
                {
                    *outputData = resultData;
                    *outputSize = static_cast<unsigned int>(bytesRead);
                    callbackStatus = C4JStorage::eGeneralData_Callback_StatusValue;
                }
                else
                    std::free(resultData);
            }
        }
        if (callbackStatus != C4JStorage::eGeneralData_Callback_StatusValue)
        {
            if (outputData != nullptr)
                *outputData = nullptr;
            if (outputSize != nullptr)
                *outputSize = 0;
            callbackStatus = 1;
        }
    }
    else if (operation == 2)
    {
        const xbox360::Result write = XboxFileSystemServiceInstance().WriteFileAtomic(
            path.c_str(), writeData, writeSize);
        if (write.Succeeded())
            callbackStatus = 3;
        else if (write.status == xbox360::Status::NoSpace)
            callbackStatus = 5;
        else
            callbackStatus = 4;
    }

    std::free(writeData);
    if (callback != nullptr)
        callback(context, slot, static_cast<C4JStorage::eGeneralData_Callback_Status>(callbackStatus), 0);
}

int CStorage::GetSaveDeviceSelected(unsigned int)
{
    return 1;
}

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

void CStorage::SetOptionsIcon(unsigned char* data, unsigned int size)
{
    unsigned char* replacement = nullptr;
    if (data != nullptr && size != 0)
    {
        replacement = static_cast<unsigned char*>(std::malloc(size));
        if (replacement != nullptr)
            std::memcpy(replacement, data, size);
    }
    std::free(g_xboxOptionsIcon);
    g_xboxOptionsIcon = replacement;
    g_xboxOptionsIconSize = replacement != nullptr ? size : 0;
}

std::string CStorage::GetOptionsFilename(int profile)
{
    if (profile < 0 || profile >= 4)
        return std::string();

    std::string filename("options_");
    unsigned int value = static_cast<unsigned int>(profile);
    char digit[10];
    unsigned int digitCount = 0;
    do
    {
        digit[digitCount++] = static_cast<char>('0' + value % 10);
        value /= 10;
    } while (value != 0 && digitCount < sizeof(digit));

    while (digitCount > 0)
        filename += digit[--digitCount];
    return filename;
}

unsigned int CStorage::SaveOptionsThreadProc(int)
{ return 0; }

unsigned int CStorage::LoadOptionsThreadProc(int)
{ return 0; }

void CStorage::CheckForProfileUpdatesRequired()
{}

void CStorage::ProcessOptionsUpdate()
{}

void CStorage::TickOptions()
{}

int CStorage::IsOptionsWriteInProgress()
{ return 0; }

void CStorage::DeleteOptionsFile(int profile)
{
    DeleteOptionsData(profile);
}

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

unsigned int CStorage::GetOptionsIconSize()
{ return g_xboxOptionsIconSize; }

unsigned char* CStorage::GetOptionsIconData()
{ return g_xboxOptionsIcon; }


void C4JStorage::SetSaveDeviceSelected(unsigned int, bool)
{
}
