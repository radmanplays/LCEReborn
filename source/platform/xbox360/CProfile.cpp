#include "platform/xbox360/CProfile.hpp"

#include <cstring>
#include <cwchar>
#include <algorithm>
#include <string>

C_4JProfile* gProfile = nullptr;
CProfile* gProfileInstance = nullptr;

namespace
{
bool ValidQuadrant(int quadrant)
{
    return quadrant >= 0 && quadrant < 4;
}

int HexDigit(char value)
{
    if (value >= '0' && value <= '9')
        return value - '0';
    if (value >= 'a' && value <= 'f')
        return value - 'a' + 10;
    if (value >= 'A' && value <= 'F')
        return value - 'A' + 10;
    return -1;
}

void MultiplyFnv128(unsigned long long& high, unsigned long long& low)
{
    const unsigned long long lowPrime = 0x13bULL;
    const unsigned long long lowLow = (low & 0xffffffffULL) * lowPrime;
    const unsigned long long lowHigh = (low >> 32) * lowPrime;
    const unsigned long long carry = (lowHigh + (lowLow >> 32)) >> 32;
    const unsigned long long productLow = lowLow + (lowHigh << 32);
    high = high * lowPrime + carry + (low << 24);
    low = productLow;
}
}

CProfile::CProfile()
    : mFatalTrophyErrorId(0),
      mProfileProcessState(eProfileProcessState_Idle),
      mPlayerName(LocalPlayerName()),
      mSignInChange(false),
      mPrimaryPlayerChanged(false),
      mSignedInUserCount(0),
      mSignedInUsersMask(0),
      mRequestOnline(false),
      mRequestGuest(false),
      mRequestSubAccount(false),
      mRequestForce(false),
      mRequestTrial(false),
      mRequestFromGame(false),
      mLockedProfile(-1),
      mSignInUIHandler(nullptr),
      mPickerPad(-1),
      mSignInChoicesHandler(nullptr),
      mSignInUIContext(nullptr),
      mSignInChoicesPending(false),
      mSignInChoicesAccepted(false),
      mSignInChoice(0),
      mSignInChoiceExtra(0),
      mOfflineProfileHandler(nullptr),
      mOfflineProfileContext(nullptr),
      mOfflineProfileQuadrant(-1),
      mGetStringHandler(nullptr),
      mPlayerListTitleId(0),
      mServiceId(nullptr),
      mMinimumAge(99),
      mNetworkAvailable(false),
      mNetworkStatus(false),
      mFriendPresenceOnline(false),
      mSystemUIShowing(false),
      mLeaderboardDisable(false),
      mPrimaryPad(0),
      mLiveConnectionStatus(0),
      mSignInChangeHandler(nullptr),
      mSignInChangeContext(nullptr),
      mProfileReadErrorHandler(nullptr),
      mProfileReadErrorContext(nullptr),
      mNotificationsHandler(nullptr),
      mNotificationsContext(nullptr),
      mPresenceUpdatePending(false),
      mRichPresenceTitleId(0),
      mRichPresenceSettingHandler(nullptr),
      mFriendPresenceHandler(nullptr),
      mFriendPresenceContext(nullptr),
      mRichPresenceStringHandler(nullptr),
      mAwardHandler(nullptr),
      mAwardContext(nullptr),
      mAwardThread(nullptr),
      mAwardThreadExit(true)
{
    std::memset(mNetworkAccountId, 0, sizeof(mNetworkAccountId));
    std::memset(mCurrentGameActivity, 0, sizeof(mCurrentGameActivity));
    std::memset(mAchievementsByPad, 0, sizeof(mAchievementsByPad));
    std::memset(mAwardRegistrations, 0, sizeof(mAwardRegistrations));
    InitializeCriticalSection(&mInitSaveDirCriticalSection);
    InitializeCriticalSection(&mAwardMutex);
    gProfile = this;
    gProfileInstance = this;
    QuerySigninStatus();
}

CProfile::~CProfile()
{
    AwardManagerOnDestroy();
    DeleteCriticalSection(&mInitSaveDirCriticalSection);
    DeleteCriticalSection(&mAwardMutex);
    if (gProfile == this)
        gProfile = nullptr;
    if (gProfileInstance == this)
        gProfileInstance = nullptr;
}

void CProfile::Initialise(const void*, const void*, unsigned short, unsigned int, unsigned int, unsigned int*, int, unsigned int*)
{}

int CProfile::GetLockedProfile()
{ return {}; }

void CProfile::SetLockedProfile(int)
{}

bool CProfile::IsSignedIn(int)
{ return true; }

bool CProfile::IsSignedInLive(int)
{ return {}; }

bool CProfile::IsSigningIn(int)
{ return {}; }

bool CProfile::IsGuest(int)
{ return true; }

int CProfile::RequestSignInUI(bool, bool, bool, bool, bool, SignInUIHandler, void*, int)
{ return {}; }

int CProfile::RequestSignInUI(bool, bool, bool, bool, bool, bool, SignInUIHandler, void*, int)
{ return {}; }

int CProfile::SignInUser(int)
{ return {}; }

int CProfile::SignInAs(int pad, const PcPlayerProfile* chosen)
{ return {}; }

std::vector<PcPlayerProfile> CProfile::UnusedLauncherProfiles()
{ return {}; }

ACTUuid CProfile::UuidFromHex(const std::string& hex)
{ return {}; }

void CProfile::SignOutUser(int)
{}

void CProfile::SetUserSigningIn(int, bool)
{}

int CProfile::DisplayOfflineProfile(OfflineProfileHandler, void*, int)
{ return {}; }

void CProfile::RequestConvertOfflineToGuestUI(SignInUIHandler, void*, int)
{}

void CProfile::SetPrimaryPlayerChanged(bool)
{}

int CProfile::QuerySigninStatus()
{ return {}; }

void CProfile::GetXUID(int, PlayerUID* pXuid, bool)
{
    if (pXuid)
        std::memset(pXuid, 0, sizeof(PlayerUID));
}

int CProfile::AreXUIDSEqual(PlayerUID, PlayerUID)
{ return {}; }

bool CProfile::AllowedToPlayMultiplayer(int)
{ return {}; }

void CProfile::AllowedPlayerCreatedContent(int, bool, int*, int*)
{}

bool CProfile::CanViewPlayerCreatedContent(int, bool, PlayerUID*, unsigned int)
{ return {}; }

bool CProfile::GetProfileAvatar(int, AvatarHandler, void*)
{ return {}; }

void CProfile::CancelProfileAvatarRequest()
{}

void CProfile::SetGetStringFunc(GetStringHandler)
{}

void CProfile::SetPlayerListTitleID(int)
{}

void CProfile::SetFatalTrophyErrorID(int)
{}

int CProfile::GetPrimaryPad()
{ return 0; }

void CProfile::SetPrimaryPad(int)
{}

void CProfile::ClearGameUsers()
{}

wchar_t* CProfile::GetMiiName(int)
{ return (wchar_t*)L"Player"; }

wchar_t* CProfile::GetGamertag(int)
{ return (wchar_t*)L"Player"; }

std::wstring CProfile::GetDisplayName(int)
{ return L"Player"; }

char* CProfile::GetNetworkAccountID()
{ return {}; }

void CProfile::SetSignInChangeCallback(SignInChangeHandler, void*)
{}

void CProfile::SetSignInChoicesComplete(bool, int, int)
{}

void CProfile::SetNotificationsCallback(NotificationsHandler, void*)
{}

bool CProfile::RegionIsNorthAmerica()
{ return {}; }

bool CProfile::LocaleIsUSorCanada()
{ return {}; }

int CProfile::GetLiveConnectionStatus()
{ return {}; }

bool CProfile::IsSystemUIDisplayed()
{ return {}; }

void CProfile::SetProfileReadErrorCallback(ProfileReadErrorHandler, void*)
{}

void CProfile::ResetProfileProcessState()
{}

void CProfile::Tick()
{}

void CProfile::RegisterAward(int, int, eAwardType, int, int)
{}

int CProfile::GetAwardId(int)
{ return {}; }

eAwardType CProfile::GetAwardType(int)
{ return {}; }

bool CProfile::CanBeAwarded(int, int)
{ return {}; }

void CProfile::Award(int, int, bool)
{}

bool CProfile::IsAwardsFlagSet(int, int)
{ return {}; }

void CProfile::SetOnAwardHandler(AwardHandler, void*)
{}

void CProfile::Terminate()
{}

void CProfile::RichPresenceRegisterPresenceString(int, int)
{}

void CProfile::RichPresenceRegisterContext(int, int)
{}

void CProfile::RichPresenceRegisterContextString(int, int, int)
{}

void CProfile::RichPresenceInit(int, int)
{}

void CProfile::SetRichPresenceContextValue(int, int, int)
{}

void CProfile::SetCurrentGameActivity(int, int, bool)
{}

void CProfile::SetRichPresenceSettingFn(RichPresenceSettingHandler)
{}

void CProfile::SetFriendPresenceChangeCallback(FriendPresenceHandler, void*)
{}

void CProfile::SetRichPresenceGetStringCallback(RichPresenceStringHandler)
{}

void CProfile::SetFriendPresenceOnline(bool)
{}

void CProfile::SetNetworkStatus(bool)
{}

void CProfile::SetNetworkStatusWithoutSigninChange(bool)
{}

void CProfile::TryToConnectOnline()
{}

unsigned int CProfile::GetSignedInUsersMask()
{ return {}; }

void CProfile::RefreshChatAndContentRestrictions(ProfileReadErrorHandler, void*)
{}

bool CProfile::GetChatAndContentRestrictions(int, bool, bool*, bool*, int*)
{ return {}; }

void CProfile::SetServiceID(char*)
{}

void CProfile::HandleNetworkTicket(int, void*)
{}

void CProfile::SetMinimumAge(int)
{}

unsigned int CProfile::getUserID(int)
{ return {}; }

int CProfile::getQuadrant(ACTUuid&)
{ return {}; }

void CProfile::SetSignInChoicesCallback(SignInChoicesHandler)
{}

bool CProfile::IsHasAchievementsFile(int)
{ return {}; }

void CProfile::SetSignInChange(bool)
{}

bool CProfile::GetChatAndContentRestrictions(int, bool*, bool*, int*)
{ return {}; }

void CProfile::CheckForSignInChange()
{}

bool CProfile::GetSignInChange()
{ return {}; }

bool CProfile::PrimaryPlayerChanged()
{ return {}; }

bool CProfile::PrimaryPlayerHasSignedOutDialogBox(bool)
{ return {}; }

void CProfile::SetProfileProcessState(EProfileProcessState)
{}

bool CProfile::IsValidPlayer(int)
{ return {}; }

int CProfile::GetSlotId(int)
{ return {}; }

const wchar_t* CProfile::getStringFromID(int)
{ return {}; }

void CProfile::CreatePresenceString(int, std::wstring&)
{}

void CProfile::SetPresenceString(int)
{}

void CProfile::RichPresenceOnCreate()
{}

void CProfile::TickRichPresence()
{}

void CProfile::DebugPrintf(const char*, ...)
{}

void CProfile::SystemOnCreate()
{}

void CProfile::SetLeaderboardDisable(bool)
{}

void CProfile::CallSignInChangeCallback(bool)
{}

bool CProfile::AddAwardManagerTask(CAchievements*)
{ return {}; }

int CProfile::GetRegistrationId(int) const
{ return {}; }

void CProfile::OnSignout(int)
{}

void CProfile::OnSignin(int)
{}

CAchievements* CProfile::getAchievements(int)
{ return {}; }

CAchievements* CProfile::getAchievementsByPad(int) const
{ return {}; }

bool CProfile::callAwardManagerCallback(int, int) const
{ return {}; }

CAchievements* CProfile::nextAwardManagerTask()
{ return {}; }

void CProfile::EnterInitSaveDirCS()
{}

void CProfile::LeaveInitSaveDirCS()
{}

bool CProfile::initSaveDirectory(unsigned char)
{ return {}; }

void CProfile::readAwardManagerFile(CAchievements*)
{}

void CProfile::writeAwardManagerFile(CAchievements*)
{}

int CProfile::AwardManagerThreadProc(void*)
{ return {}; }

void CProfile::AwardManagerOnCreate()
{}

void CProfile::AwardManagerTick()
{}

void CProfile::AwardManagerOnDestroy()
{}

int CProfile::CreateAvatarTexture(int)
{ return {}; }

std::wstring CProfile::LocalPlayerName()
{ return {}; }

void CProfile::SetPlayerName(const std::wstring& name)
{}

void CProfile::ProfilePickerClosed(int pad, const PcPlayerProfile* chosen)
{}

ACTUuid CProfile::LocalPlayerUuid(const std::wstring&)
{ return {}; }


CProfile::CONTEXTVAL::CONTEXTVAL()
{
}

CProfile::PROFILE_DETAILS::PROFILE_DETAILS()
{
}
