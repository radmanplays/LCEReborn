#include "game/core/CConsoleMinecraftApp.hpp"
#include "game/core/ConsoleUIController.hpp"
#include "game/core/Compression.hpp"
#include "game/core/GameSettings.hpp"
#include "game/core/InfoBarManager.hpp"
#include "game/core/IntCache.hpp"
#include "game/core/L10N.hpp"
#include "game/core/LeaderboardManager.hpp"
#include "game/core/Minecraft.hpp"
#include "game/core/PIXNamedEvents.hpp"
#include "game/core/ShutdownManager.hpp"
#include "game/core/StatsCounter.hpp"
#include "game/core/VideoSettings.hpp"
#include "game/data/ElementStorage.hpp"
#include "game/client/audio/SoundEngine.hpp"
#include "game/client/render/Renderer.hpp"
#include "game/client/render/Tesselator.hpp"
#include "game/client/render/Textures.hpp"
#include "game/item/FireworksRecipe.hpp"
#include "game/network/CGameNetworkManager.hpp"
#include "game/network/PackTransfer.hpp"
#include "game/util/AABB.hpp"
#include "game/util/Vec3.hpp"
#include "game/util/phys__Vec2.hpp"
#include "game/world/Level.hpp"
#include "game/world/block/Block.hpp"
#include "game/world/chunk/LevelChunk.hpp"
#include "game/world/chunk/OldChunkStorage.hpp"
#include "platform/xbox360/C4JThreadImpl.hpp"
#include "platform/xbox360/CInput.hpp"
#include "platform/xbox360/CProfile.hpp"
#include "platform/xbox360/CStorage.hpp"
#include "platform/xbox360/FileApi.hpp"
#include "platform/xbox360/FileSystem.hpp"

#include <cstdlib>
#include <cstring>

extern void DefineActions();
extern void PopupToast(void*, int, int, int, int);

int main()
{
    C4JThreadImpl::SetMainThreadID();
    ShutdownManager::Initialise();

    if (gProfile == nullptr)
        gProfile = new CProfile();

    Compression::CreateNewThreadStorage();
    gRenderer->Initialise();
    g_pInput->Initialise(1, EControllerActions_Count, 0x17);

    DefineActions();
    g_pInput->SetJoypadMapArraySetupComplete();
    g_pInput->SetKeyRepeatRate(0.3f, 0.2f);
    g_pInput->SetDeadzoneAndMovementRange(0, 20000, 0x7fff);

    gApp.loadMediaArchive();
    gProfile->SetMinimumAge(7);
    L10N::loadStringTable();

    const int uiWidth = gRenderer->IsWidescreen() ? 1280 : 640;
    const int uiHeight = gRenderer->IsWidescreen() ? 720 : 480;
    gConsoleUIController.init(uiWidth, uiHeight);
    gApp.InitTime();

    static unsigned int profileDefaults[5] = {};
    gProfile->Initialise(nullptr, nullptr, 0x22, 5, 4, profileDefaults, 0x1e60,
                         &gApp.mGameDefinedDataChangedBitmask);
    gProfile->SetSignInChoicesCallback(CConsoleMinecraftApp::RequestSignInUIChoices);
    gProfile->SetOnAwardHandler(PopupToast, nullptr);
    RegisterAwardsWithProfileManager();

    bool noSpaceForSaveQuota = false;
    gStorage->Init(0, L"", "savegame.dat", 51000000, nullptr, nullptr, "", &noSpaceForSaveQuota);
    gApp.SetNoSpaceForSaveQuota(noSpaceForSaveQuota);
    gProfile->SetSignInChangeCallback(
        static_cast<CProfile::SignInChangeHandler>(CMinecraftApp::SignInChangeCallback), &gApp);
    gProfile->SetProfileReadErrorCallback(CMinecraftApp::ProfileReadErrorCallback, &gApp);

    gStorage->InitialiseGenericData();
    gStorage->InitialiseProfileData(0x22, 5, 4, profileDefaults, 0x1e60,
                                    &gApp.mGameDefinedDataChangedBitmask);
    gStorage->SetDefaultOptionsCallback(CMinecraftApp::DefaultOptionsCallback, &gApp);
    gStorage->SetOptionsDataCallback(CMinecraftApp::OptionsDataCallback, &gApp);
    gStorage->SetOldProfileVersionCallback(GameSettings::OldProfileVersionCallback, &gApp);
    gStorage->SetGameSaveFolderPrefix("");
    gStorage->SetMaxSaves(99);

    arrayWithLength<unsigned char> thumbnail =
        gApp.getArchiveFile(L"DefaultSaveThumbnail64x64.png", false);
    gStorage->SetDefaultImages(nullptr, 0, nullptr, 0, thumbnail.data, thumbnail.length);
    gStorage->SetIncompleteSaveCallback(CConsoleMinecraftApp::Callback_SaveGameIncomplete, &gApp);
    delete[] thumbnail.data;
    gStorage->SetSaveTitle(L"Default Save");
    gStorage->SetOpenDirFn(OpenDir);
    gStorage->SetReadDirFn(ReadDir);
    gStorage->SetCloseDirFn(CloseDir);
    gStorage->SetDLCPackageRoot("DLCDrive");
    PackReceiver::TidyCache();

    Tesselator::CreateNewThreadStorage(0x100000);
    AABB::CreateNewThreadStorage();
    Vec3::CreateNewThreadStorage();
    phys::Vec2::CreateNewThreadStorage();
    IntCache::CreateNewThreadStorage();
    OldChunkStorage::CreateNewThreadStorage();
    Level::enableLightingCache();
    Block::CreateNewThreadStorage();
    FireworksRecipe::CreateNewThreadStorage();
    LevelChunk::CreateNewThreadStorage();
    ElementStorage::staticCtor();
    ElementStorage::CreateNewThreadStorage(ElementStorage::eHESThreadId_Main);

    VideoSettings::Load("video.txt");
    Minecraft::main();
    Minecraft* minecraft = Minecraft::GetInstance();
    if (minecraft == nullptr)
        gApp.FatalLoadError(L"Minecraft initialisation failed");

    gApp.InitGameSettings();
    gStorage->ReadFromProfile(0, 0);
    gApp.InitialiseTips();
    g_pLeaderboardManager->OpenSession();
    CGameNetworkManager::sInstance.Initialise();
    CGameNetworkManager::sInstance.SetLocalGame(true);

    for (;;)
    {
        InfoBarManager::StartTimingCategory(InfoBarManager::eTimingCagegory_Frame);
        gRenderer->StartFrame();
        gApp.UpdateTime();

        g_pInput->Tick();
        gProfile->Tick();
        gStorage->Tick();
        gRenderer->Tick();
        CGameNetworkManager::sInstance.DoWork();
        g_pLeaderboardManager->Tick();

        if (gApp.GetGameStarted() != 0)
        {
            minecraft->run_middle();
            gApp.SetAppPaused(CGameNetworkManager::sInstance.IsLocalGame()
                              && CGameNetworkManager::sInstance.GetPlayerCount() == 1
                              && gConsoleUIController.IsPauseMenuDisplayed(gProfile->GetPrimaryPad()));
        }
        else
        {
            minecraft->mSoundEngine->tick(nullptr, 0.0f);
            minecraft->mTextures->tick(true, false, false);
            IntCache::Reset();
            if (gApp.GetReallyChangingSessionType() != 0)
                minecraft->tickAllConnections();
        }

        minecraft->mSoundEngine->playMusicTick();
        InfoBarManager::StartTimingCategory(InfoBarManager::eTimingCagegory_UITick);
        gConsoleUIController.tick();
        InfoBarManager::EndTimingCategory(InfoBarManager::eTimingCagegory_UITick);

        gRenderer->ResetRenderState();
        InfoBarManager::StartTimingCategory(InfoBarManager::eTimingCagegory_UIRender);
        gConsoleUIController.render();
        InfoBarManager::EndTimingCategory(InfoBarManager::eTimingCagegory_UIRender);
        InfoBarManager::EndTimingCategory(InfoBarManager::eTimingCagegory_Frame);

        gRenderer->Present();
        gRenderer->Set_matrixDirty();
        gConsoleUIController.CheckMenuDisplayed();

        if (gApp.mGameDefinedDataChangedBitmask != 0)
        {
            for (int player = 0; player < 4; ++player)
            {
                if ((gApp.mGameDefinedDataChangedBitmask & (1u << player)) == 0)
                    continue;
                unsigned char* data = gStorage->GetGameDefinedProfileData(player);
                GameSettings::ClearGameSettingsChangedFlag(player);
                GameSettings::ApplyGameSettingsChanged(player);
                if (minecraft->mStats[player] != nullptr)
                {
                    minecraft->mStats[player]->clear();
                    minecraft->mStats[player]->parse(data);
                }
            }
            gApp.mGameDefinedDataChangedBitmask = 0;
        }

        CGameNetworkManager::sInstance.DoWork();
        gApp.HandleXuiActions();
        Vec3::resetPool();
    }
}
