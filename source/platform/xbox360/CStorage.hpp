#ifndef PLATFORM_XBOX360_CSTORAGE_HPP
#define PLATFORM_XBOX360_CSTORAGE_HPP

#include <stdint.h>
#include <string>
#include <vector>

#include "platform/C4JStorage.hpp"

const unsigned int SAVE_DATA_QUOTA = 0x1E000000;
const unsigned int PNG_CHUNK_TYPE_IEND = 0x49454e44U;
const unsigned int PNG_CHUNK_TYPE_TEXT = 0x74455874U;

struct CONTENT_DATA
{
    unsigned int state;
    unsigned char source;
    unsigned char reserved[7];
    char name[256];
    char path[640];
    int index;
};

class CStorage : public C4JStorage
{
public:
    struct DriveMapping
    {
        std::string drive;
        std::string path;

        DriveMapping();
        DriveMapping(const std::string&, const std::string&);
    };

    CStorage();
    ~CStorage();

    virtual void Tick();
    virtual void Init(unsigned int, const wchar_t*, const char*, int, SavingMessageCallback, void*, const char*, bool*);
    virtual void SetGameSaveFolderTitle(const wchar_t*);
    virtual void SetSaveCacheFolderTitle(const wchar_t*);
    virtual void SetOptionsFolderTitle(const wchar_t*);
    virtual void SetCorruptSaveName(const wchar_t*);
    virtual void SetGameSaveFolderPrefix(const char*);
    virtual void SetMaxSaves(int);
    virtual void SetDefaultImages(unsigned char*, unsigned int, unsigned char*, unsigned int, unsigned char*,
                                  unsigned int);
    virtual void SetIncompleteSaveCallback(IncompleteSaveCallback, void*);
    virtual void SetSaveDisabled(bool);
    virtual unsigned char GetSaveDisabled();
    virtual void ResetSaveData();
    virtual int DoesSaveExist(bool*);
    virtual int EnoughSpaceForAMinSaveGame();
    virtual C4JStorage::ESaveGameState GetSaveState();
    virtual int GetSavesInfo(int, SavesInfoCallback, void*, const char*);
    virtual SAVE_DETAILS* ReturnSavesInfo();
    virtual void ClearSavesInfo();
    virtual C4JStorage::ESaveGameState LoadSaveDataThumbnail(SAVE_INFO*, int (*)(void*, unsigned char*, unsigned int),
                                                             void*);
    virtual C4JStorage::ESaveGameState LoadSaveData(SAVE_INFO*, LoadCallback, void*);
    virtual int GetSaveSize();
    virtual void GetSaveData(void*, unsigned int*);
    virtual int GetSaveUniqueNumber(int*);
    virtual int GetSaveUniqueFilename(char*);
    virtual void SetSaveUniqueFilename(char*);
    virtual int GetSaveUniqueFileDir(char*);
    virtual void SetSaveTitle(const wchar_t*);
    virtual void* AllocateSaveData(unsigned int);
    virtual void SetSaveDataSize(unsigned int);
    virtual void GetDefaultSaveImage(unsigned char**, unsigned int*);
    virtual void GetDefaultSaveThumbnail(unsigned char**, unsigned int*);
    virtual void SetSaveImages(unsigned char*, unsigned int, unsigned char*, unsigned int, unsigned char*,
                               unsigned int);
    virtual C4JStorage::ESaveGameState SaveSaveData(SaveCallback, void*);
    virtual void ContinueIncompleteOperation();
    virtual void CancelIncompleteOperation();
    virtual C4JStorage::ESaveGameState DeleteSaveData(SAVE_INFO*, SaveCallback, void*);
    virtual C4JStorage::ESaveGameState CopySaveData(SAVE_INFO*, CopyCallback, CopyProgressCallback, void*);
    virtual C4JStorage::ESaveGameState RenameSaveData(int, wchar_t*, SaveCallback, void*);
    virtual void GetSaveImage(unsigned char**, int*);
    virtual void GetSaveThumbnail(unsigned char**, int*);
    virtual void InitialiseProfileData(unsigned short, unsigned int, unsigned int, unsigned int*, int, unsigned int*);
    virtual int SetDefaultOptionsCallback(DefaultOptionsCallback, void*);
    virtual void SetOptionsDataCallback(OptionsDataCallback, void*);
    virtual int SetOldProfileVersionCallback(OldProfileVersionCallback, void*);
    virtual C4JStorage::PROFILESETTINGS* GetDashboardProfileSettings(int);
    virtual unsigned char* GetGameDefinedProfileData(int);
    virtual void ReadFromProfile(int, int);
    virtual void WriteToProfile(int, bool, bool);
    virtual void DeleteOptionsData(int);
    virtual void ForceQueuedProfileWrites(int);
    virtual int IsOptionsWriteInProgressOrPending(int);
    virtual void InitialiseGenericData();
    virtual int ReadFromGenericData(int, const std::wstring&, void**, unsigned int*, GenericDataCallback, void*);
    virtual int WriteToGenericData(int, const std::wstring&, void*, unsigned int, GenericDataCallback, void*);
    virtual void DeleteGenericData(int, const std::wstring&);
    virtual int GetSaveDeviceSelected(unsigned int);
    virtual int ReadTMSFile(int, C4JStorage::eGlobalStorage, C4JStorage::eTMS_FileType, wchar_t*, unsigned char**,
                            unsigned int*, int (*)(void*, wchar_t*, int, bool, C4JStorage::eTMS_FileType), void*, int);
    virtual int WriteTMSFile(int, C4JStorage::eGlobalStorage, wchar_t*, unsigned char*, unsigned int);
    virtual int DeleteTMSFile(int, C4JStorage::eGlobalStorage, wchar_t*);
    virtual void SetOpenDirFn(DirectoryOpenCallback);
    virtual void SetReadDirFn(DirectoryReadCallback);
    virtual void SetCloseDirFn(DirectoryCloseCallback);
    virtual void SetDLCPackageRoot(const char*);
    virtual int GetInstalledDLC(int, InstalledDLCCallback, void*);
    virtual intptr_t GetDLC(unsigned int);
    virtual int MountInstalledDLC(int, unsigned int, DLCMountCallback, void*, const char*);
    virtual int UnmountInstalledDLC(const char*);
    virtual int GetMountedDLCFileList(const char*, std::vector<std::string>&);
    virtual int GetMountedDLCIndex();
    virtual std::string GetMountedPath(std::string);
    virtual std::string GetPacksFolder();
    virtual std::string GetPackCacheFolder();
    virtual int AddInstalledPack(const char* path, const char* name);
    virtual void ForgetServerPacks();
    virtual bool ListFiles(const std::string& root, std::vector<std::string>& paths,
                           std::vector<unsigned long long>& sizes);
    virtual bool DeletePath(const std::string& path);
    virtual bool RenamePath(const std::string& from, const std::string& to);
    virtual bool CreateDirectories(const std::string& path);

    void DisplaySavingMessages();
    void Init(SavingMessageCallback, void*, const char*);
    void MakeCRCTable();
    unsigned int UpdateCRC(unsigned int, unsigned char*, int);
    unsigned int CRC(unsigned char*, int);
    void ClearProfileWriteTimer(int);
    void SetOptionsIcon(unsigned char*, unsigned int);
    std::string GetOptionsFilename(int);
    unsigned int SaveOptionsThreadProc(int);
    unsigned int LoadOptionsThreadProc(int);
    void CheckForProfileUpdatesRequired();
    void ProcessOptionsUpdate();
    void TickOptions();
    int IsOptionsWriteInProgress();
    void DeleteOptionsFile(int);
    static int saveInfoSortfn(const void*, const void*);
    unsigned int GetSavesInfoThreadProc();
    unsigned int LoadGameThreadProc();
    void CreateSaveUniqueName();
    void AddTextFieldToPNG(unsigned char*, unsigned int, unsigned char*, unsigned int, unsigned int);
    unsigned int SaveGameThreadProc();
    unsigned int DeleteGameThreadProc();
    unsigned int CopyGameThreadProc();
    unsigned int RenameGameThreadProc();
    void InitSaveGame(unsigned int, const wchar_t*, const char*, int, bool*);
    void SetDefaultImages(unsigned char*, unsigned int, unsigned char*, unsigned int);
    void TickSaveGame();
    void AddInstalled(CONTENT_DATA&);
    void AddPack(const std::string&, unsigned char, const char* label = NULL);
    unsigned int EnumerateLocalDLCPackages();
    void MountInstalledContent();
    void DLCOnCreate();
    void TickDLC();
    unsigned int LoadGenericDataThreadProc(int);
    unsigned int SaveGenericDataThreadProc(int);
    void GenericDataTick();
    unsigned int GetOptionsIconSize();
    unsigned char* GetOptionsIconData();

private:
    int m_reserved;
};

#endif
