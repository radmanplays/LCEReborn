#include "platform/xbox360/CStorage.hpp"
#include "platform/xbox360/FileApi.hpp"

#include <cstdlib>
#include <cstring>

CStorage::CStorage()
{}

CStorage::~CStorage()
{}

void CStorage::Tick()
{}

static char g_xboxSavePath[512] = "save.dat";
static void* g_xboxSaveData = nullptr;
static unsigned int g_xboxSaveSize = 0;

void CStorage::Init(unsigned int, const wchar_t*, const char*, int, SavingMessageCallback, void*, const char*, bool*)
{
    // Real Xbox storage is file-based through the XDK file wrappers above.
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

void CStorage::SetDefaultImages(unsigned char*, unsigned int, unsigned char*, unsigned int, unsigned char*, unsigned int)
{}

void CStorage::SetIncompleteSaveCallback(IncompleteSaveCallback, void*)
{}

void CStorage::SetSaveDisabled(bool)
{}

unsigned char CStorage::GetSaveDisabled()
{ return {}; }

void CStorage::ResetSaveData()
{}

int CStorage::DoesSaveExist(bool* exists)
{
    if (exists)
        *exists = (GetFileAttributesA(g_xboxSavePath) != INVALID_FILE_ATTRIBUTES);
    return 1;
}

int CStorage::EnoughSpaceForAMinSaveGame()
{ return {}; }

C4JStorage::ESaveGameState CStorage::GetSaveState()
{ return C4JStorage::ESaveGame_Idle; }

int CStorage::GetSavesInfo(int, SavesInfoCallback, void*, const char*)
{ return {}; }

SAVE_DETAILS* CStorage::ReturnSavesInfo()
{ return {}; }

void CStorage::ClearSavesInfo()
{}

C4JStorage::ESaveGameState CStorage::LoadSaveDataThumbnail(SAVE_INFO*, int (*)(void*, unsigned char*, unsigned int), void*)
{ return {}; }

C4JStorage::ESaveGameState CStorage::LoadSaveData(SAVE_INFO*, LoadCallback callback, void* param)
{
    int file = LceXboxCreateFileA(g_xboxSavePath, 0x80000000u, 0, nullptr, 3, 0, 0);
    if (file == INVALID_HANDLE_VALUE)
        return C4JStorage::ESaveGame_LoadFailed;
    unsigned int high = 0;
    unsigned int size = GetFileSize(file, &high);
    if (size == INVALID_FILE_SIZE)
    {
        LceXboxCloseHandle(file);
        return C4JStorage::ESaveGame_LoadFailed;
    }
    if (g_xboxSaveData)
        std::free(g_xboxSaveData);
    g_xboxSaveData = std::malloc(size ? size : 1);
    g_xboxSaveSize = size;
    unsigned int read = 0;
    LceXboxReadFile(file, g_xboxSaveData, size, &read, nullptr);
    LceXboxCloseHandle(file);
    if (callback)
        callback(param, g_xboxSaveData, size);
    return C4JStorage::ESaveGame_LoadComplete;
}

int CStorage::GetSaveSize()
{ return {}; }

void CStorage::GetSaveData(void* destination, unsigned int* size)
{
    if (size)
        *size = g_xboxSaveSize;
    if (destination && g_xboxSaveData)
        std::memcpy(destination, g_xboxSaveData, g_xboxSaveSize);
}

int CStorage::GetSaveUniqueNumber(int*)
{ return {}; }

int CStorage::GetSaveUniqueFilename(char*)
{ return {}; }

void CStorage::SetSaveUniqueFilename(char*)
{}

int CStorage::GetSaveUniqueFileDir(char*)
{ return {}; }

void CStorage::SetSaveTitle(const wchar_t*)
{}

void* CStorage::AllocateSaveData(unsigned int size)
{
    if (g_xboxSaveData)
        std::free(g_xboxSaveData);
    g_xboxSaveData = std::malloc(size ? size : 1);
    g_xboxSaveSize = size;
    return g_xboxSaveData;
}

void CStorage::SetSaveDataSize(unsigned int size)
{
    g_xboxSaveSize = size;
}

void CStorage::GetDefaultSaveImage(unsigned char**, unsigned int*)
{}

void CStorage::GetDefaultSaveThumbnail(unsigned char**, unsigned int*)
{}

void CStorage::SetSaveImages(unsigned char*, unsigned int, unsigned char*, unsigned int, unsigned char*, unsigned int)
{}

C4JStorage::ESaveGameState CStorage::SaveSaveData(SaveCallback callback, void* param)
{
    int file = LceXboxCreateFileA(g_xboxSavePath, 0x40000000u, 0, nullptr, 2, 0, 0);
    if (file == INVALID_HANDLE_VALUE)
        return C4JStorage::ESaveGame_SaveFailed;
    unsigned int written = 0;
    LceXboxWriteFile(file, g_xboxSaveData, g_xboxSaveSize, &written, nullptr);
    LceXboxCloseHandle(file);
    if (callback)
        callback(param);
    return C4JStorage::ESaveGame_SaveComplete;
}

void CStorage::ContinueIncompleteOperation()
{}

void CStorage::CancelIncompleteOperation()
{}

C4JStorage::ESaveGameState CStorage::DeleteSaveData(SAVE_INFO*, SaveCallback, void*)
{ return {}; }

C4JStorage::ESaveGameState CStorage::CopySaveData(SAVE_INFO*, CopyCallback, CopyProgressCallback, void*)
{ return {}; }

C4JStorage::ESaveGameState CStorage::RenameSaveData(int, wchar_t*, SaveCallback, void*)
{ return {}; }

void CStorage::GetSaveImage(unsigned char**, int*)
{}

void CStorage::GetSaveThumbnail(unsigned char**, int*)
{}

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
{ return {}; }

void CStorage::ForgetServerPacks()
{}

bool CStorage::ListFiles(const std::string& root, std::vector<std::string>& paths, std::vector<unsigned long long>& sizes)
{ return {}; }

bool CStorage::DeletePath(const std::string& path)
{ return {}; }

bool CStorage::RenamePath(const std::string& from, const std::string& to)
{ return {}; }

bool CStorage::CreateDirectories(const std::string& path)
{ return {}; }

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

void CStorage::AddPack(const std::string&, unsigned char, const char* label)
{}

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
