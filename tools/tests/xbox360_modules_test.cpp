#include "game/core/CriticalSection.hpp"
#include "platform/xbox360/C4JEventArrayImpl.hpp"
#include "platform/xbox360/C4JEventImpl.hpp"
#include "platform/xbox360/C4JThreadImpl.hpp"
#include "platform/xbox360/Runtime.hpp"
#include "platform/xbox360/Xbox360FileSystem.hpp"
#include "platform/xbox360/Xbox360Graphics.hpp"
#include "platform/xbox360/Xbox360Input.hpp"
#include "platform/xbox360/Renderer.hpp"
#include "game/client/audio/PlatformSoundEngineImpl.hpp"
#include "platform/xbox360/CStorage.hpp"
#include "platform/xbox360/Xbox360VertexFormat.hpp"

#include <atomic>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <d3d9.h>
#include <xinputdefs.h>

#define LCE_XBOX_FILEAPI_NO_ALIASES 1
#include "platform/xbox360/FileApi.hpp"
#include "platform/xbox360/FileSystem.hpp"
#include "platform/xbox360/CInput.hpp"
#include "platform/xbox360/CProfile.hpp"
#include "platform/xbox360/CStorage.hpp"


long InterlockedCompareExchangeRelease(volatile long* destination, long exchange, long comparand);
long long InterlockedCompareExchangeRelease64(volatile long long* destination, long long exchange, long long comparand);

namespace
{
std::atomic<int> g_runs(0);
std::atomic<int> g_deleteRuns(0);

int ReturnSeven(void*)
{
    g_runs.fetch_add(1);
    return 7;
}

int DeleteOnExitEntry(void*)
{
    g_deleteRuns.fetch_add(1);
    return 0;
}

bool WaitForFlag(const std::atomic<int>& flag, int expected)
{
    for (int attempt = 0; attempt < 2000 && flag.load() != expected; ++attempt)
        Sleep(1);
    return flag.load() == expected;
}


void TestRendererVertexFormats()
{
    xbox360::TerrainVertex packed[4] = {
        {1024, -2048, 3072, 0xFC00u, 4096, -8192, 0xA55Au, -16},
        {-1024, 0, 512, 0x03E0u, 8192, 0, 0x5AA5u, -16},
        {0, 1024, -512, 0x001Fu, -4096, 4096, 0xFFFFu, -16},
        {2048, 2048, 2048, 0x8000u, 0, 0, 0x0000u, -16}
    };
    xbox360::ExpandedTerrainVertex expanded[4];
    assert(xbox360::DecodeTerrainVertices(packed, 4, expanded, 4));
    assert(expanded[0].x == 1.0f && expanded[0].y == -2.0f && expanded[0].z == 3.0f);
    assert(expanded[0].u == 0.5f && expanded[0].v == -1.0f);
    assert(expanded[0].packedColor == 0xFC00u && expanded[0].packedLight == 0xA55Au);
    assert(expanded[0].baseXOffset == -16);
    assert(!xbox360::DecodeTerrainVertices(packed, 4, expanded, 3));
    assert(!xbox360::DecodeTerrainVertices(NULL, 4, expanded, 4));

    uint16_t quadIndices[12] = {};
    size_t generatedIndices = 0;
    assert(xbox360::BuildQuadTriangleIndices(8, quadIndices, 12, generatedIndices));
    assert(generatedIndices == 12);
    const uint16_t expectedQuadIndices[12] = {0, 1, 2, 0, 2, 3, 4, 5, 6, 4, 6, 7};
    assert(memcmp(quadIndices, expectedQuadIndices, sizeof(expectedQuadIndices)) == 0);
    assert(!xbox360::BuildQuadTriangleIndices(7, quadIndices, 12, generatedIndices));
    assert(!xbox360::BuildQuadTriangleIndices(8, quadIndices, 11, generatedIndices));
    assert(xbox360::BuildQuadTriangleIndices(0, NULL, 0, generatedIndices));
    assert(generatedIndices == 0);
    xbox360::VertexLayout layout;
    assert(xbox360::ResolveVertexLayout(C4JRender::eVertexType_Default, layout));
    assert(layout.stride == 32 && !layout.compact && !layout.hasLayerData);
    assert(xbox360::ResolveVertexLayout(C4JRender::eVertexType_Terrain, layout));
    assert(layout.stride == 16 && layout.compact && layout.hasLayerData);
    assert(xbox360::ResolveVertexLayout(C4JRender::eVertexType_DefaultLighting, layout));
    assert(layout.stride == 32);
    assert(xbox360::ResolveVertexLayout(C4JRender::eVertexType_TexGen, layout));
    assert(layout.stride == 32);
    assert(xbox360::ResolveVertexLayout(C4JRender::eVertexType_UI, layout));
    assert(layout.stride == 8);
    assert(xbox360::ResolveVertexLayout(C4JRender::eVertexType_ScalingGridUI, layout));
    assert(layout.stride == 8);
    assert(xbox360::ResolveVertexLayout(C4JRender::eVertexType_TiledUI, layout));
    assert(layout.stride == 8);
    assert(xbox360::ResolveVertexLayout(C4JRender::eVertexType_ColouredUI, layout));
    assert(layout.stride == 20);
    assert(xbox360::ResolveVertexLayout(C4JRender::eVertexType_Entity, layout));
    assert(layout.stride == 32);
    assert(xbox360::ResolveVertexLayout(C4JRender::eVertexType_EntityLighting, layout));
    assert(layout.stride == 32);
    assert(!xbox360::ResolveVertexLayout(C4JRender::eVertexType_Count, layout));

    xbox360::PrimitiveTopology topology;
    assert(xbox360::ResolvePrimitiveTopology(C4JRender::ePrimitiveType_Triangles, topology));
    assert(topology == xbox360::PrimitiveTopology::TriangleList);
    assert(xbox360::ResolvePrimitiveTopology(C4JRender::ePrimitiveType_TriangleStrip, topology));
    assert(topology == xbox360::PrimitiveTopology::TriangleStrip);
    assert(xbox360::ResolvePrimitiveTopology(C4JRender::ePrimitiveType_TriangleFan, topology));
    assert(topology == xbox360::PrimitiveTopology::TriangleFan);
    assert(xbox360::ResolvePrimitiveTopology(C4JRender::ePrimitiveType_Quads, topology));
    assert(topology == xbox360::PrimitiveTopology::QuadList);
    assert(xbox360::ResolvePrimitiveTopology(C4JRender::ePrimitiveType_Lines, topology));
    assert(topology == xbox360::PrimitiveTopology::LineList);
    assert(xbox360::ResolvePrimitiveTopology(C4JRender::ePrimitiveType_LineStrip, topology));
    assert(topology == xbox360::PrimitiveTopology::LineStrip);
}



struct ProfileCallbackState
{
    bool called;
    bool accepted;
    int choice;
    int extra;
    unsigned int mask;
};

int ProfileSignInCallback(void* context, bool accepted, int choice, int extra)
{
    ProfileCallbackState* state = static_cast<ProfileCallbackState*>(context);
    state->called = true;
    state->accepted = accepted;
    state->choice = choice;
    state->extra = extra;
    return 0;
}

void ProfileChangeCallback(void* context, bool, unsigned int mask)
{
    ProfileCallbackState* state = static_cast<ProfileCallbackState*>(context);
    state->mask = mask;
}

void TestXboxOfflineProfile()
{
    CProfile profile;
    profile.SetPlayerName(L"Local Player");
    ProfileCallbackState callback = {false, false, -1, -1, 0};
    profile.SetSignInChangeCallback(&ProfileChangeCallback, &callback);
    profile.Initialise(NULL, NULL, 0, 0, 0, NULL, 0, NULL);
    assert(profile.IsSignedIn(0));
    assert(!profile.IsSignedInLive(0));
    assert(!profile.IsGuest(0));
    assert(profile.GetSignedInUsersMask() == 1u);
    assert(profile.IsValidPlayer(0));
    assert(profile.GetSlotId(0) == 1);
    assert(profile.GetSlotId(1) == 0);
    profile.RegisterAward(12, 321, eAwardType_None, 44, 55);
    assert(profile.GetRegistrationId(12) == 321);
    assert(profile.GetAwardId(12) == 12);
    assert(!profile.CanBeAwarded(0, 12));
    assert(!profile.IsAwardsFlagSet(0, 12));
    assert(!profile.RegionIsNorthAmerica());
    assert(!profile.LocaleIsUSorCanada());
    assert(profile.AllowedToPlayMultiplayer(0));
    assert(profile.GetDisplayName(0) == L"Local Player");

    PlayerUID offlineId(0);
    profile.GetXUID(0, &offlineId, false);
    assert((offlineId.flags & PlayerUID::FlagUuid) != 0);
    bool hasIdentityByte = false;
    for (size_t index = 0; index < sizeof(offlineId.uuid.data); ++index)
        hasIdentityByte = hasIdentityByte || offlineId.uuid.data[index] != 0;
    assert(hasIdentityByte);

    profile.Tick();
    assert(callback.mask == 1u);

    profile.SignOutUser(0);
    profile.Tick();
    assert(!profile.IsSignedIn(0));
    assert(profile.GetSignedInUsersMask() == 0u);
    assert(!profile.AllowedToPlayMultiplayer(0));

    callback.called = false;
    callback.accepted = false;
    callback.choice = -1;
    callback.extra = -1;
    assert(profile.RequestSignInUI(false, false, false, false, false,
                                   &ProfileSignInCallback, &callback, -1) == 0);
    profile.Tick();
    assert(callback.called && callback.accepted);
    assert(callback.choice == 0);
    assert(profile.IsSignedIn(0));
    assert(!profile.IsSignedInLive(0));
}

struct SaveCallbackState
{
    bool called;
    bool success;
};

int SaveCallbackForTest(void* context, bool success)
{
    SaveCallbackState* state = static_cast<SaveCallbackState*>(context);
    state->called = true;
    state->success = success;
    return 0;
}

int LoadCallbackForTest(void* context, bool failed, bool complete)
{
    SaveCallbackState* state = static_cast<SaveCallbackState*>(context);
    state->called = true;
    state->success = !failed && complete;
    return 0;
}

struct SaveListState
{
    bool called;
    bool complete;
    int count;
};

int SaveListCallbackForTest(void* context, SAVE_DETAILS* details, bool complete)
{
    SaveListState* state = static_cast<SaveListState*>(context);
    state->called = true;
    state->complete = complete;
    state->count = details != NULL ? details->count : -1;
    return 0;
}

struct ThumbnailCallbackState
{
    bool called;
    unsigned int size;
};

int ThumbnailCallbackForTest(void* context, unsigned char*, unsigned int size)
{
    ThumbnailCallbackState* state = static_cast<ThumbnailCallbackState*>(context);
    state->called = true;
    state->size = size;
    return 0;
}

struct OfflineOptionsCallbackState
{
    bool defaultCalled;
    bool dataCalled;
    int profile;
    C4JStorage::eOptionsCallback status;
};

int DefaultOptionsCallbackForTest(void* context, C4JStorage::PROFILESETTINGS*, int profile)
{
    OfflineOptionsCallbackState* state = static_cast<OfflineOptionsCallbackState*>(context);
    state->defaultCalled = true;
    state->profile = profile;
    return 0;
}

int OptionsDataCallbackForTest(void* context, int profile, unsigned short,
                               C4JStorage::eOptionsCallback status)
{
    OfflineOptionsCallbackState* state = static_cast<OfflineOptionsCallbackState*>(context);
    state->dataCalled = true;
    state->profile = profile;
    state->status = status;
    return 0;
}

struct GenericDataCallbackState
{
    bool called;
    int slot;
    int status;
};

int GenericDataCallbackForTest(void* context, int slot,
                               C4JStorage::eGeneralData_Callback_Status status, int)
{
    GenericDataCallbackState* state = static_cast<GenericDataCallbackState*>(context);
    state->called = true;
    state->slot = slot;
    state->status = static_cast<int>(status);
    return 0;
}



bool gSoundBankLoadedForTest = false;

void SoundBankLoadedForTest()
{
    gSoundBankLoadedForTest = true;
}

void TestXboxSilentAudioBackend()
{
    PlatformSoundEngineImpl audio;
    audio.init(NULL, &SoundBankLoadedForTest);
    assert(gSoundBankLoadedForTest);

    bool systemMusicPlaying = true;
    audio.tick(NULL, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, -1.0f,
               NULL, NULL, NULL, &systemMusicPlaying);
    assert(!systemMusicPlaying);
    assert(!audio.openStream(NULL));
    assert(audio.isStreamComplete());
    audio.startSound(NULL, 0, NULL);
    audio.startStream(NULL, NULL);
    audio.stopStream();
    audio.shutdown();
}

void TestXboxRendererMatrices()
{
    assert(gRenderer != NULL);
    assert(gRendererInstance == gRenderer);
    assert(!gRenderer->IsInitialised());

    gRenderer->MatrixMode(0);
    gRenderer->MatrixSetIdentity();
    gRenderer->MatrixTranslate(2.0f, 3.0f, 4.0f);
    float* model = gRenderer->MatrixGet(0);
    assert(model != NULL);
    assert(model[12] == 2.0f && model[13] == 3.0f && model[14] == 4.0f);

    gRenderer->MatrixPush();
    gRenderer->MatrixScale(2.0f, 2.0f, 2.0f);
    gRenderer->MatrixPop();
    model = gRenderer->MatrixGet(0);
    assert(model[12] == 2.0f && model[13] == 3.0f && model[14] == 4.0f);

    gRenderer->MatrixSetIdentity();
    gRenderer->MatrixRotate(1.57079632679f, 0.0f, 0.0f, 1.0f);
    model = gRenderer->MatrixGet(0);
    assert(model[1] > 0.99f && model[4] < -0.99f);

    gRenderer->MatrixMode(1);
    gRenderer->MatrixSetIdentity();
    gRenderer->MatrixPerspective(70.0f, 16.0f / 9.0f, 0.1f, 1000.0f);
    float* projection = gRenderer->MatrixGet(1);
    assert(projection[11] == -1.0f);
    assert(projection[14] < 0.0f);

    const unsigned int unsupportedBefore = gRenderer->GetUnsupportedDrawCallCount();
    xbox360::TerrainVertex vertices[4] = {};
    gRenderer->DrawVertices(C4JRender::ePrimitiveType_Quads, 4, vertices,
                            C4JRender::eVertexType_Terrain,
                            C4JRender::ePixelShaderType_Terrain, NULL);
    assert(gRenderer->GetUnsupportedDrawCallCount() == unsupportedBefore + 1);
}

void TestCStoragePersistence()
{
    char root[] = "/tmp/lce-xbox360-save-XXXXXX";
    assert(mkdtemp(root) != NULL);
    char savePath[512];
    snprintf(savePath, sizeof(savePath), "%s/world.sav", root);

    CStorage storage;
    bool noSpaceForSaveQuota = true;
    storage.Init(0, L"", savePath, 99, NULL, NULL, "", &noSpaceForSaveQuota);
    assert(!noSpaceForSaveQuota);
    assert(storage.EnoughSpaceForAMinSaveGame() == 1);
    assert(storage.GetSaveDisabled() == 0);
    assert(storage.GetSaveDeviceSelected(0) == 1);

    char uniqueName[128] = {};
    storage.SetSaveUniqueFilename(const_cast<char*>("world"));
    assert(storage.GetSaveUniqueFilename(uniqueName) == 1);
    assert(strcmp(uniqueName, "world") == 0);
    assert(storage.GetSaveUniqueFileDir(uniqueName) == 1);
    assert(strcmp(uniqueName, "world") == 0);

    storage.SetSaveDisabled(true);
    assert(storage.GetSaveDisabled() == 1);
    SaveCallbackState disabledState = {false, true};
    assert(storage.SaveSaveData(&SaveCallbackForTest, &disabledState)
           == C4JStorage::ESaveGame_SaveFailed);
    assert(disabledState.called && !disabledState.success);
    storage.SetSaveDisabled(false);

    const char payload[] = "save-data-v1";
    char* allocation = static_cast<char*>(storage.AllocateSaveData(sizeof(payload) - 1));
    assert(allocation != NULL);
    memcpy(allocation, payload, sizeof(payload) - 1);

    SaveCallbackState saveState = {false, false};
    assert(storage.SaveSaveData(&SaveCallbackForTest, &saveState) == C4JStorage::ESaveGame_SaveComplete);
    assert(saveState.called && saveState.success);

    bool nowExists = false;
    assert(storage.DoesSaveExist(&nowExists) == 1 && nowExists);

    storage.SetSaveTitle(L"Test World");
    SaveListState listState = {false, false, -1};
    assert(storage.GetSavesInfo(0, &SaveListCallbackForTest, &listState, "save") == 0);
    assert(listState.called && listState.complete && listState.count == 1);
    SAVE_DETAILS* saveDetails = storage.ReturnSavesInfo();
    assert(saveDetails != NULL && saveDetails->count == 1);
    assert(strcmp(saveDetails->saves[0].filename, "world") == 0);
    assert(wcscmp(saveDetails->saves[0].title, L"Test World") == 0);
    assert(saveDetails->saves[0].nandSize == sizeof(payload) - 1);
    ThumbnailCallbackState thumbnailState = {false, 0};
    assert(storage.LoadSaveDataThumbnail(&saveDetails->saves[0], &ThumbnailCallbackForTest,
                                         &thumbnailState) == C4JStorage::ESaveGame_GetThumbnail);
    assert(thumbnailState.called);
    storage.ClearSavesInfo();
    assert(storage.ReturnSavesInfo() == NULL);
    assert(storage.GetSavesInfo(0, NULL, NULL, "save") == 0);
    assert(storage.ReturnSavesInfo() != NULL);

    noSpaceForSaveQuota = true;
    storage.Init(0, L"", savePath, 99, NULL, NULL, "", &noSpaceForSaveQuota);
    assert(!noSpaceForSaveQuota);

    assert(storage.GetSaveSize() == static_cast<int>(sizeof(payload) - 1));

    const std::string nestedDirectory = std::string(root) + "/packs/nested";
    const std::string nestedFile = nestedDirectory + "/pack.bin";
    const std::string renamedFile = nestedDirectory + "/pack-renamed.bin";
    assert(storage.CreateDirectories(nestedDirectory));
    const char packPayload[] = "pack-file";
    assert(XboxFileSystemServiceInstance().WriteFileAtomic(
        nestedFile.c_str(), packPayload, sizeof(packPayload) - 1).Succeeded());

    std::vector<std::string> listedPaths;
    std::vector<unsigned long long> listedSizes;
    assert(storage.ListFiles(root, listedPaths, listedSizes));
    assert(listedPaths.size() == 2 && listedSizes.size() == 2);
    bool foundPack = false;
    for (size_t index = 0; index < listedPaths.size(); ++index)
    {
        if (listedPaths[index] == "packs/nested/pack.bin")
            foundPack = listedSizes[index] == sizeof(packPayload) - 1;
    }
    assert(foundPack);
    assert(storage.RenamePath(nestedFile, renamedFile));
    assert(storage.DeletePath(std::string(root) + "/packs"));
    assert(storage.ListFiles(root, listedPaths, listedSizes));
    assert(listedPaths.size() == 1 && listedPaths[0] == "world.sav");

    storage.ResetSaveData();
    SaveCallbackState loadState = {false, false};
    assert(storage.LoadSaveData(NULL, &LoadCallbackForTest, &loadState) == C4JStorage::ESaveGame_LoadComplete);
    assert(loadState.called && loadState.success);
    assert(storage.GetSaveSize() == static_cast<int>(sizeof(payload) - 1));

    char recovered[sizeof(payload)];
    memset(recovered, 0, sizeof(recovered));
    unsigned int recoveredSize = 0;
    storage.GetSaveData(recovered, &recoveredSize);
    assert(recoveredSize == sizeof(payload) - 1);
    assert(memcmp(recovered, payload, sizeof(payload) - 1) == 0);

    assert(XboxFileSystemServiceInstance().RemoveFile(savePath).Succeeded());
    SaveCallbackState missingState = {false, false};
    assert(storage.LoadSaveData(NULL, &LoadCallbackForTest, &missingState) == C4JStorage::ESaveGame_LoadFailed);
    assert(missingState.called && !missingState.success);
    assert(storage.SaveSaveData(NULL, NULL) == C4JStorage::ESaveGame_SaveComplete);
    SaveCallbackState deleteState = {false, false};
    assert(storage.DeleteSaveData(NULL, &SaveCallbackForTest, &deleteState)
           == C4JStorage::ESaveGame_DeleteComplete);
    assert(deleteState.called && deleteState.success);
    SaveCallbackState renameState = {false, true};
    assert(storage.RenameSaveData(0, const_cast<wchar_t*>(L"Renamed"),
                                  &SaveCallbackForTest, &renameState)
           == C4JStorage::ESaveGame_RenameFailed);
    assert(renameState.called && !renameState.success);
    nowExists = true;
    assert(storage.DoesSaveExist(&nowExists) == 1 && !nowExists);

    unsigned int profileDefaults[4] = {};
    unsigned int profileChangedMask = 0;
    storage.InitialiseProfileData(0x22, 4, 4, profileDefaults, 32, &profileChangedMask);
    OfflineOptionsCallbackState profileState = {
        false, false, -1, C4JStorage::eOptions_Callback_Idle
    };
    storage.SetDefaultOptionsCallback(&DefaultOptionsCallbackForTest, &profileState);
    storage.SetOptionsDataCallback(&OptionsDataCallbackForTest, &profileState);
    storage.SetOldProfileVersionCallback(NULL, NULL);
    assert(storage.GetDashboardProfileSettings(0) != NULL);
    unsigned char* profileData = storage.GetGameDefinedProfileData(0);
    assert(profileData != NULL);
    const unsigned char profilePayload[8] = {1, 3, 5, 7, 9, 11, 13, 15};
    memcpy(profileData, profilePayload, sizeof(profilePayload));
    storage.WriteToProfile(0, true, true);
    assert(profileState.dataCalled && profileState.profile == 0);
    assert(profileState.status == C4JStorage::eOptions_Callback_Write);
    assert(storage.IsOptionsWriteInProgressOrPending(0) == 0);

    profileState.dataCalled = false;
    memset(profileData, 0, sizeof(profilePayload));
    storage.ReadFromProfile(0, 0);
    assert(profileState.dataCalled && profileState.status == C4JStorage::eOptions_Callback_Read);
    assert((profileChangedMask & 1u) != 0);
    assert(memcmp(profileData, profilePayload, sizeof(profilePayload)) == 0);

    storage.DeleteOptionsData(0);
    assert(profileState.status == C4JStorage::eOptions_Callback_Read_CorruptDeleted);
    profileState.defaultCalled = false;
    profileState.dataCalled = false;
    storage.ReadFromProfile(0, 0);
    assert(profileState.defaultCalled && profileState.dataCalled);
    assert(profileState.status == C4JStorage::eOptions_Callback_Read_Fail);

    storage.InitialiseGenericData();
    const unsigned char genericPayload[6] = {2, 4, 6, 8, 10, 12};
    GenericDataCallbackState genericState = {false, -1, -1};
    assert(storage.WriteToGenericData(0, L"world-options", const_cast<unsigned char*>(genericPayload),
                                      sizeof(genericPayload), &GenericDataCallbackForTest,
                                      &genericState) == 1);
    assert(!genericState.called);
    storage.Tick();
    assert(genericState.called && genericState.slot == 0 && genericState.status == 3);

    genericState.called = false;
    void* genericReadData = NULL;
    unsigned int genericReadSize = 0;
    assert(storage.ReadFromGenericData(0, L"world-options", &genericReadData, &genericReadSize,
                                       &GenericDataCallbackForTest, &genericState) == 1);
    storage.Tick();
    assert(genericState.called && genericState.status == 0);
    assert(genericReadData != NULL && genericReadSize == sizeof(genericPayload));
    assert(memcmp(genericReadData, genericPayload, sizeof(genericPayload)) == 0);
    std::free(genericReadData);

    storage.DeleteGenericData(0, L"world-options");
    genericState.called = false;
    genericReadData = NULL;
    genericReadSize = 0;
    assert(storage.ReadFromGenericData(0, L"world-options", &genericReadData, &genericReadSize,
                                       &GenericDataCallbackForTest, &genericState) == 1);
    storage.Tick();
    assert(genericState.called && genericState.status == 1);
    assert(genericReadData == NULL && genericReadSize == 0);
    assert(storage.ReadFromGenericData(0, L"../escape", &genericReadData, &genericReadSize,
                                       &GenericDataCallbackForTest, &genericState) == 0);

    storage.ResetSaveData();
    assert(rmdir(root) == 0);
}

void TestEventModes()
{
    C4JEventImpl automatic(C4JEvent::Mode0);
    automatic.Set();
    assert(automatic.WaitForSignal(0) == C4JEvent::WaitSignalled);
    assert(automatic.WaitForSignal(0) == C4JEvent::WaitTimeout);
    automatic.Set();
    automatic.Clear();
    assert(automatic.WaitForSignal(0) == C4JEvent::WaitTimeout);
    assert(automatic.WaitForSignal(5) == C4JEvent::WaitTimeout);

    C4JEventImpl manual(C4JEvent::Mode1);
    manual.Set();
    assert(manual.WaitForSignal(0) == C4JEvent::WaitSignalled);
    assert(manual.WaitForSignal(0) == C4JEvent::WaitSignalled);
    manual.Clear();
    assert(manual.WaitForSignal(0) == C4JEvent::WaitTimeout);
}

void TestEventArrayAutomaticMode()
{
    const unsigned int waitSignalled = 0;
    const unsigned int waitTimeout = 0x102;
    C4JEventArrayImpl events(3, C4JEventArray::Mode0);
    assert(events.WaitForAll(0) == waitTimeout);
    assert(events.WaitForAny(0) == waitTimeout);
    events.Set(1);
    assert(events.WaitForAny(0) == waitSignalled);
    assert(events.WaitForSingle(1, 0) == waitTimeout);
    events.SetAll();
    assert(events.WaitForAll(0) == waitSignalled);
    assert(events.WaitForAll(0) == waitTimeout);
    events.Set(2);
    assert(events.WaitForSingle(2, 0) == waitSignalled);
    assert(events.WaitForSingle(2, 0) == waitTimeout);
    events.Set(-1);
    events.Set(3);
    events.Clear(3);
    assert(events.WaitForSingle(3, 0) == waitTimeout);
}

void TestEventArrayManualMode()
{
    const unsigned int waitSignalled = 0;
    const unsigned int waitTimeout = 0x102;
    C4JEventArrayImpl events(2, C4JEventArray::Mode1);
    events.Set(1);
    assert(events.WaitForAny(0) == waitSignalled);
    assert(events.WaitForAny(0) == waitSignalled);
    events.ClearAll();
    assert(events.WaitForAny(0) == waitTimeout);
    events.SetAll();
    assert(events.WaitForAll(0) == waitSignalled);
    assert(events.WaitForAll(0) == waitSignalled);
    events.ClearAll();
    assert(events.WaitForAll(0) == waitTimeout);

    C4JEventArrayImpl empty(0, C4JEventArray::Mode0);
    assert(empty.WaitForAll(0) == waitSignalled);
    assert(empty.WaitForAny(0) == waitTimeout);
}

void TestThreadLifecycle()
{
    C4JThreadImpl::SetMainThreadID();
    assert(C4JThread::isMainThread());
    assert(C4JThread::getCurrentThread() == C4JThreadImpl::getCurrentThread());
    assert(C4JThread::getCurrentThreadName() != NULL);

    C4JThreadImpl thread(&ReturnSeven, NULL, "worker", 0);
    assert(!thread.hasStarted());
    thread.SetProcessor(2);
    assert(thread.GetProcessor() == 2);
    thread.Run();
    assert(thread.hasStarted());
    assert(thread.WaitForCompletion(1000) == C4JEvent::WaitSignalled);
    assert(!thread.isRunning());
    assert(thread.GetExitCode() == 7);
    thread.Run();
    assert(g_runs.load() == 1);
    assert(thread.getName() != NULL);

    C4JThreadImpl* detached = new C4JThreadImpl(&DeleteOnExitEntry, NULL, "delete", 0);
    detached->SetDeleteOnExit(true);
    detached->Run();
    assert(WaitForFlag(g_deleteRuns, 1));
    Sleep(20);
}

void TestCriticalSection()
{
    C4JCriticalSection criticalSection;
    InitializeCriticalSection(&criticalSection);
    EnterCriticalSection(&criticalSection);
    assert(TryEnterCriticalSection(&criticalSection) != 0);
    LeaveCriticalSection(&criticalSection);
    LeaveCriticalSection(&criticalSection);
    DeleteCriticalSection(&criticalSection);
}

void TestRuntimeHelpers()
{
    volatile long value = 0;
    assert(InterlockedCompareExchangeRelease(&value, 5, 0) == 0);
    assert(value == 5);
    assert(InterlockedCompareExchangeRelease(&value, 9, 0) == 5);
    assert(value == 5);
    volatile long long wideValue = 0;
    assert(InterlockedCompareExchangeRelease64(&wideValue, 7, 0) == 0);
    assert(wideValue == 7);
    assert(GetLastFileErrorCodeForViewer() == 0);
}

void TestInputService()
{
    fake_xinput::SetController(0, 0, 0, 0, 0, 0, 0, 0, 0);
    fake_xinput::SetController(1, 1, 0x1001, 0, 0, 0, 0, 0, 0);
    fake_xinput::SetController(2, 1, 0, 32767, 0, 0, -32768, 255, 30);

    xbox360::XboxInputService input;
    xbox360::RawControllerState raw;
    bool connected = true;
    assert(input.PollController(0, raw, connected).status == xbox360::Status::NotInitialized);
    assert(input.Initialize().Succeeded());
    assert(input.Initialize().status == xbox360::Status::AlreadyInitialized);

    assert(input.PollController(0, raw, connected).Succeeded());
    assert(!connected && raw.buttons == 0);
    assert(input.PollController(1, raw, connected).Succeeded());
    assert(connected && raw.buttons == (xbox360::ButtonA | xbox360::ButtonDpadUp));
    assert(input.PollController(2, raw, connected).Succeeded());
    assert(connected && raw.leftX == 32767 && raw.rightY == -32768);
    assert(raw.leftTrigger == 255 && raw.rightTrigger == 30);
    assert(input.PollController(4, raw, connected).status == xbox360::Status::InvalidArgument);

    xbox360::ControllerState state;
    assert(input.PollState(1, state).Succeeded());
    assert(state.connected && state.connectedThisFrame);
    assert(state.leftTrigger == 0.0f && state.rightTrigger == 0.0f);
    assert(input.PollState(0, state).Succeeded());
    assert(!state.connected && !state.connectedThisFrame && !state.disconnectedThisFrame);
    assert(input.PollState(4, state).status == xbox360::Status::InvalidArgument);

    input.Shutdown();
    assert(input.PollController(0, raw, connected).status == xbox360::Status::NotInitialized);
    assert(input.Initialize().Succeeded());
    input.Shutdown();
}

void TestGraphicsService()
{
    fake_d3d9::Reset();
    xbox360::XboxGraphicsService graphics;
    assert(graphics.BeginFrame().status == xbox360::Status::NotInitialized);
    assert(graphics.Present().status == xbox360::Status::NotInitialized);
    assert(graphics.Initialize().Succeeded());
    assert(graphics.IsInitialized());
    assert(fake_d3d9::CreateCount() == 1);
    assert(graphics.Initialize().status == xbox360::Status::AlreadyInitialized);

    graphics.SetClearColor(0xFF112233u);
    assert(graphics.BeginFrame().Succeeded());
    assert(fake_d3d9::ClearCount() == 1);
    assert(fake_d3d9::LastClearFlags() == (D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER));
    assert(fake_d3d9::LastClearColor() == 0xFF112233u);
    assert(graphics.Present().Succeeded());
    assert(fake_d3d9::PresentCount() == 1);

    graphics.Shutdown();
    assert(!graphics.IsInitialized());
    assert(fake_d3d9::ReleaseCount() == 1);
    graphics.Shutdown();
    assert(fake_d3d9::ReleaseCount() == 1);

    fake_d3d9::CreateResult() = -1;
    assert(graphics.Initialize().status == xbox360::Status::IoError);
    assert(!graphics.IsInitialized());
    fake_d3d9::CreateResult() = 0;
}

void TestCInput()
{
    fake_xinput::SetController(0, 1, xbox360::ButtonA, 32767, 0, 0, -32768, 255, 0);
    fake_xinput::SetController(1, 1, xbox360::ButtonX, 0, 0, 0, 0, 0, 0);
    fake_xinput::SetController(2, 0, 0, 0, 0, 0, 0, 0, 0);
    fake_xinput::SetController(3, 1, xbox360::ButtonStart, 0, 0, 0, 0, 0, 0);

    CInput input;
    input.Initialise(4, 64, 32);
    input.SetDeadzoneAndMovementRange(10000, 10000, 0x7fff);
    const unsigned char actionA = 40;
    const unsigned char actionX = 41;
    const unsigned char actionRightDown = 42;
    const unsigned char actionRightUp = 43;
    const unsigned char actionRightRight = 44;
    const unsigned char actionRightLeft = 45;
    const unsigned char menuStart = 5;
    input.SetGameJoypadMaps(0, actionA, 1u << 0);
    input.SetGameJoypadMaps(1, actionX, 1u << 2);
    input.SetGameJoypadMaps(0, actionRightDown, 1u << 18);
    input.SetGameJoypadMaps(0, actionRightUp, 1u << 19);
    input.SetGameJoypadMaps(0, actionRightRight, 1u << 16);
    input.SetGameJoypadMaps(0, actionRightLeft, 1u << 17);
    input.SetGameJoypadMaps(0, menuStart, 1u << 0);
    input.SetJoypadMapArraySetupComplete();
    input.Tick();

    assert(input.IsPadConnected(0) == 1);
    assert(input.IsPadConnected(1) == 1);
    assert(input.IsPadConnected(2) == 0);
    assert(input.IsPadConnected(3) == 1);
    assert(input.IsDRCConnected() == 1);
    assert(input.GetGameJoypadMaps(0, actionA) == (1u << 0));
    assert(input.GetValue(0, actionA, false) == (1u << 0));
    assert(input.GetValue(1, actionX, false) == (1u << 2));
    assert(input.ButtonDown(0, actionA));
    assert(input.ButtonPressed(0, actionA, 0));
    assert(!input.ButtonReleased(0, actionA));
    assert(input.GetJoypadStick_LX(0, false) > 0.99f);
    assert(input.GetJoypadStick_RY(0, false) < -0.99f);
    assert(input.GetValue(0, actionRightDown, false) == (1u << 18));
    assert(input.GetJoypadLTrigger(0, false) == 255);
    assert(input.GetJoypadRTrigger(0, false) == 0);
    const float triggerBefore = input.GetJoypadLTrigger(0, false);
    assert(triggerBefore == 255);

    fake_xinput::SetController(0, 1, xbox360::ButtonA, 32767, 0, 0, 32767, 255, 0);
    input.Tick();
    assert(input.GetValue(0, actionRightUp, false) == (1u << 19));

    fake_xinput::SetController(0, 1, xbox360::ButtonA, 32767, 0, 32767, 0, 255, 0);
    input.Tick();
    assert(input.GetValue(0, actionRightRight, false) == (1u << 16));

    fake_xinput::SetController(0, 1, xbox360::ButtonA, 32767, 0, -32768, 0, 255, 0);
    input.Tick();
    assert(input.GetValue(0, actionRightLeft, false) == (1u << 17));

    input.SetMenuDisplayed(0, true);
    assert(input.GetJoypadStick_LX(0, true) == 0.0f);
    assert(input.GetJoypadLTrigger(0, true) == 0);
    assert(!input.ButtonDown(0, actionA));
    assert(input.ButtonDown(0, menuStart));
    assert(!input.ButtonPressed(0, actionA, 0));
    input.SetMenuDisplayed(0, false);

    input.Tick();
    assert(!input.ButtonPressed(0, actionA, 0));
    assert(input.ButtonDown(0, actionA));

    fake_xinput::SetController(0, 0, 0, 0, 0, 0, 0, 0, 0);
    input.Tick();
    assert(input.IsPadConnected(0) == 0);
    assert(input.ButtonReleased(0, actionA));
    assert(!input.ButtonDown(0, actionA));
    assert(input.GetJoypadStick_LX(0, false) == 0.0f);
    assert(input.RequestKeyboard(L"", L"", 0, 16, NULL, NULL, C_4JInput::EKeyboardMode_0) == 0);
    assert(input.GetTouchPadData(0, C_4JInput::ETouchType_0, false) == NULL);
    assert(input.IsLocalMultiplayerAvailable() == 1);
    assert(input.LockPad(0, 1) == 1);
    assert(input.IsPadLocked(0) == 1);
    assert(input.UnlockPad(0) >= 0);
}

void TestFileApiWrappers()
{
    char root[] = "/tmp/lce-xbox360-api-XXXXXX";
    assert(mkdtemp(root) != NULL);

    char nested[512];
    char file[512];
    char renamed[512];
    char inside[512];
    snprintf(nested, sizeof(nested), "%s/saves/nested", root);
    snprintf(file, sizeof(file), "%s/saves/world.bin", root);
    snprintf(renamed, sizeof(renamed), "%s/saves/world-old.bin", root);
    snprintf(inside, sizeof(inside), "%s/saves/nested/inside.txt", root);

    assert(XboxCreateDirectories(nested));
    assert((LceXboxGetFileAttributesA(nested) & FILE_ATTRIBUTE_DIRECTORY) != 0);
    assert(LceXboxGetFileAttributesA(file) == INVALID_FILE_ATTRIBUTES);

    int handle = LceXboxCreateFileA(file, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
    assert(handle != INVALID_HANDLE_VALUE);
    const char payload[] = "hello world";
    unsigned int written = 0;
    assert(LceXboxWriteFile(handle, payload, sizeof(payload) - 1, &written, NULL) == 1);
    assert(written == sizeof(payload) - 1);
    LceXboxCloseHandle(handle);

    handle = LceXboxCreateFileA(file, GENERIC_WRITE, 0, NULL, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
    assert(handle != INVALID_HANDLE_VALUE);
    const char suffix[] = "!";
    assert(LceXboxWriteFile(handle, suffix, 1, &written, NULL) == 1 && written == 1);
    LceXboxCloseHandle(handle);

    handle = LceXboxCreateFileA(file, GENERIC_READ, 0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, 0);
    assert(handle != INVALID_HANDLE_VALUE);
    unsigned int high = 0;
    assert(LceXboxGetFileSize(handle, &high) == sizeof(payload));
    assert(high == 0);
    char buffer[32];
    memset(buffer, 0, sizeof(buffer));
    unsigned int read = 0;
    assert(LceXboxReadFile(handle, buffer, 5, &read, NULL) == 1 && read == 5);
    assert(strcmp(buffer, "hello") == 0);
    assert(LceXboxSetFilePointer(handle, 6, NULL, FILE_BEGIN) == 6);
    memset(buffer, 0, sizeof(buffer));
    assert(LceXboxReadFile(handle, buffer, sizeof(buffer) - 1, &read, NULL) == 1 && read == 6);
    assert(strcmp(buffer, "world!") == 0);
    LceXboxCloseHandle(handle);
    assert(LceXboxGetFileAttributesA(file) == FILE_ATTRIBUTE_NORMAL);

    handle = LceXboxCreateFileA(inside, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
    assert(handle != INVALID_HANDLE_VALUE);
    LceXboxCloseHandle(handle);

    int directory = 0;
    assert(LceXboxOpenDir(nested, &directory) == 1);
    FSDirEntry entry;
    bool foundInside = false;
    while (LceXboxReadDir(&directory, &entry))
    {
        if (strcmp(entry.name, "inside.txt") == 0)
        {
            foundInside = !entry.isDirectory && entry.size == 0;
            break;
        }
    }
    assert(foundInside);
    assert(LceXboxCloseDir(&directory) == 1);

    _WIN32_FIND_DATAA findData;
    const int findHandle = LceXboxFindFirstFileA(file, &findData);
    assert(findHandle != INVALID_HANDLE_VALUE);
    assert(strcmp(findData.cFileName, "world.bin") == 0);
    LceXboxCloseHandle(findHandle);

    assert(XboxRename(file, renamed));
    assert(LceXboxGetFileAttributesA(file) == INVALID_FILE_ATTRIBUTES);
    assert(LceXboxGetFileAttributesA(renamed) == FILE_ATTRIBUTE_NORMAL);
    assert(LceXboxMoveFileA(renamed, file) == 1);
    assert(LceXboxGetFileAttributesA(file) == FILE_ATTRIBUTE_NORMAL);

    void* block = LceXboxVirtualAlloc(NULL, 4096, 0x2000, 4);
    assert(block != NULL);
    assert(LceXboxVirtualAlloc(block, 4096, 0x1000, 4) == block);
    assert(LceXboxVirtualFree(block, 4096, 0x8000) == 1);

    assert(XboxRemoveAll(nested));
    assert(LceXboxGetFileAttributesA(nested) == INVALID_FILE_ATTRIBUTES);
    assert(LceXboxDeleteFileA(file) == 1);
    assert(LceXboxDeleteFileA(file) == 0);
    assert(XboxRemoveAll(file));

    char saves[512];
    snprintf(saves, sizeof(saves), "%s/saves", root);
    assert(rmdir(saves) == 0);
    assert(rmdir(root) == 0);
}

void TestFileSystemService()
{
    char root[] = "/tmp/lce-xbox360-fs-XXXXXX";
    assert(mkdtemp(root) != NULL);

    char nested[512];
    char savePath[512];
    snprintf(nested, sizeof(nested), "%s/saves/nested", root);
    snprintf(savePath, sizeof(savePath), "%s/saves/world.bin", root);

    xbox360::XboxFileSystemService files;
    size_t bytesRead = 0;
    const char payload[] = "hello world";
    assert(files.ReadFile(savePath, NULL, 0, bytesRead).status == xbox360::Status::NotInitialized);
    assert(files.Initialize().Succeeded());
    assert(files.Initialize().status == xbox360::Status::AlreadyInitialized);

    assert(files.CreateDirectories(nested).Succeeded());
    assert(files.CreateDirectories(nested).Succeeded());
    assert(files.ReadFile(savePath, NULL, 0, bytesRead).status == xbox360::Status::NotFound);
    assert(files.RemoveFile(savePath).status == xbox360::Status::NotFound);

    assert(files.WriteFileAtomic(savePath, payload, sizeof(payload) - 1).Succeeded());
    char buffer[32];
    memset(buffer, 0, sizeof(buffer));
    assert(files.ReadFile(savePath, buffer, sizeof(buffer), bytesRead).Succeeded());
    assert(bytesRead == sizeof(payload) - 1);
    assert(strcmp(buffer, payload) == 0);

    assert(files.ReadFile(savePath, buffer, 4, bytesRead).status == xbox360::Status::NoSpace);
    assert(bytesRead == sizeof(payload) - 1);

    const char replacement[] = "new";
    assert(files.WriteFileAtomic(savePath, replacement, sizeof(replacement) - 1).Succeeded());
    memset(buffer, 0, sizeof(buffer));
    assert(files.ReadFile(savePath, buffer, sizeof(buffer), bytesRead).Succeeded());
    assert(bytesRead == sizeof(replacement) - 1);
    assert(strcmp(buffer, replacement) == 0);

    assert(files.RemoveFile(savePath).Succeeded());
    assert(files.RemoveFile(savePath).status == xbox360::Status::NotFound);
    assert(files.ReadFile(savePath, buffer, sizeof(buffer), bytesRead).status == xbox360::Status::NotFound);
    assert(files.WriteFileAtomic(savePath, NULL, 1).status == xbox360::Status::InvalidArgument);

    files.Shutdown();
    assert(files.ReadFile(savePath, buffer, sizeof(buffer), bytesRead).status == xbox360::Status::NotInitialized);

    assert(rmdir(nested) == 0);
    char saves[512];
    snprintf(saves, sizeof(saves), "%s/saves", root);
    assert(rmdir(saves) == 0);
    assert(rmdir(root) == 0);
}
}

int main()
{
    TestRendererVertexFormats();
    TestXboxSilentAudioBackend();
    TestXboxRendererMatrices();
    TestXboxOfflineProfile();
    TestRuntimeHelpers();
    TestCStoragePersistence();
    TestEventModes();
    TestEventArrayAutomaticMode();
    TestEventArrayManualMode();
    TestThreadLifecycle();
    TestCriticalSection();
    TestInputService();
    TestGraphicsService();
    TestFileSystemService();
    TestFileApiWrappers();
    TestCInput();
    puts("Xbox 360 platform module tests passed.");
    return 0;
}
