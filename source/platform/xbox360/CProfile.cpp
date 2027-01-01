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
      mInitialisedSaveDirectories(0),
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

void CProfile::Initialise(const void*, const void*, unsigned short, unsigned int, unsigned int,
                          unsigned int*, int, unsigned int*)
{
    if (!IsSignedIn(0))
        SignInUser(-1);
}

int CProfile::GetLockedProfile()
{
    return mLockedProfile;
}

void CProfile::SetLockedProfile(int quadrant)
{
    if (quadrant == -1 || IsSignedIn(quadrant))
        mLockedProfile = quadrant;
}

bool CProfile::IsSignedIn(int quadrant)
{
    return ValidQuadrant(quadrant) && mProfiles[quadrant].signedIn;
}

bool CProfile::IsSignedInLive(int)
{
    return false;
}

bool CProfile::IsSigningIn(int quadrant)
{
    return ValidQuadrant(quadrant) && mProfiles[quadrant].signingIn;
}

bool CProfile::IsGuest(int)
{
    return false;
}

int CProfile::RequestSignInUI(bool online, bool guest, bool subAccount, bool trial, bool fromGame,
                              SignInUIHandler handler, void* context, int quadrant)
{
    return RequestSignInUI(online, guest, subAccount, trial, false, fromGame, handler, context, quadrant);
}

int CProfile::RequestSignInUI(bool online, bool guest, bool subAccount, bool trial, bool force,
                              bool fromGame, SignInUIHandler handler, void* context, int quadrant)
{
    mRequestOnline = online;
    mRequestGuest = guest;
    mRequestSubAccount = subAccount;
    mRequestTrial = trial;
    mRequestForce = force;
    mRequestFromGame = fromGame;
    mSignInUIHandler = handler;
    mSignInUIContext = context;
    const int result = SignInUser(quadrant);
    SetSignInChoicesComplete(result >= 0, result, quadrant);
    return 0;
}

int CProfile::SignInUser(int pad)
{
    return SignInAs(pad, nullptr);
}

int CProfile::SignInAs(int pad, const PcPlayerProfile*)
{
    int quadrant = 0;
    while (quadrant < 4 && mProfiles[quadrant].signedIn)
        ++quadrant;
    if (quadrant == 4)
        return -1;

    std::wstring playerName = mPlayerName.empty() ? std::wstring(L"Player") : mPlayerName;
    if (quadrant > 0)
    {
        unsigned int value = static_cast<unsigned int>(quadrant + 1);
        wchar_t digits[16];
        unsigned int digitCount = 0;
        do
        {
            digits[digitCount++] = static_cast<wchar_t>(L'0' + value % 10);
            value /= 10;
        } while (value != 0 && digitCount < sizeof(digits) / sizeof(digits[0]));

        playerName += L" (";
        while (digitCount > 0)
            playerName += digits[--digitCount];
        playerName += L')';
    }
    if (playerName.size() > kMaxPlayerNameLength)
        playerName.resize(kMaxPlayerNameLength);

    PROFILE_DETAILS& profile = mProfiles[quadrant];
    std::wmemset(profile.name, 0, sizeof(profile.name) / sizeof(profile.name[0]));
    std::wcsncpy(profile.name, playerName.c_str(), sizeof(profile.name) / sizeof(profile.name[0]) - 1);
    profile.uuid = LocalPlayerUuid(playerName);
    profile.onlineAccount = false;
    profile.signingIn = false;
    profile.state = 0;
    profile.signedIn = true;
    QuerySigninStatus();
    OnSignin(quadrant);
    SetSignInChange(true);
    mPrimaryPlayerChanged = quadrant == 0;
    if (pad >= 0 && pad < 4)
        mPrimaryPad = pad;
    return quadrant;
}

ACTUuid CProfile::UuidFromHex(const std::string& hex)
{
    ACTUuid result = {};
    if (hex.size() != sizeof(result.data) * 2)
        return result;
    for (size_t index = 0; index < sizeof(result.data); ++index)
    {
        const int high = HexDigit(hex[index * 2]);
        const int low = HexDigit(hex[index * 2 + 1]);
        if (high < 0 || low < 0)
            return ACTUuid{};
        result.data[index] = static_cast<unsigned char>((high << 4) | low);
    }
    return result;
}

void CProfile::SignOutUser(int quadrant)
{
    if (!IsSignedIn(quadrant))
        return;
    OnSignout(quadrant);
    PROFILE_DETAILS& profile = mProfiles[quadrant];
    profile.signedIn = false;
    profile.signingIn = false;
    profile.onlineAccount = false;
    profile.state = 0;
    std::memset(&profile.uuid, 0, sizeof(profile.uuid));
    std::memset(profile.name, 0, sizeof(profile.name));
    if (mLockedProfile == quadrant)
        mLockedProfile = -1;
    QuerySigninStatus();
    SetSignInChange(true);
}

void CProfile::SetUserSigningIn(int quadrant, bool signingIn)
{
    if (ValidQuadrant(quadrant))
        mProfiles[quadrant].signingIn = signingIn;
}

int CProfile::DisplayOfflineProfile(OfflineProfileHandler handler, void* context, int quadrant)
{
    mOfflineProfileHandler = handler;
    mOfflineProfileContext = context;
    mOfflineProfileQuadrant = quadrant;
    mProfileProcessState = eProfileProcessState_OfflineProfile;
    if (mOfflineProfileHandler != nullptr)
        mOfflineProfileHandler(mOfflineProfileContext, IsSignedIn(quadrant), quadrant);
    mProfileProcessState = eProfileProcessState_Idle;
    return 0;
}

void CProfile::RequestConvertOfflineToGuestUI(SignInUIHandler handler, void* context, int quadrant)
{
    RequestSignInUI(false, false, false, false, true, true, handler, context, quadrant);
}

void CProfile::SetPrimaryPlayerChanged(bool changed)
{
    mPrimaryPlayerChanged = changed;
}

int CProfile::QuerySigninStatus()
{
    mSignedInUserCount = 0;
    mSignedInUsersMask = 0;
    for (int quadrant = 0; quadrant < 4; ++quadrant)
    {
        if (mProfiles[quadrant].signedIn)
        {
            ++mSignedInUserCount;
            mSignedInUsersMask |= 1u << quadrant;
        }
    }
    return 0;
}

PlayerUID CProfile::QuadrantOfflineXUID(int quadrant)
{
    PlayerUID uid(0);
    if (!IsSignedIn(quadrant))
        return uid;
    uid.uuid = mProfiles[quadrant].uuid;
    uid.flags = PlayerUID::FlagUuid;
    return uid;
}

PlayerUID CProfile::QuadrantOnlineXUID(int)
{
    return PlayerUID(0);
}

void CProfile::GetXUID(int quadrant, PlayerUID* uid, bool online)
{
    if (uid == nullptr)
        return;
    *uid = online ? QuadrantOnlineXUID(quadrant) : QuadrantOfflineXUID(quadrant);
}

int CProfile::AreXUIDSEqual(PlayerUID first, PlayerUID second)
{
    if ((first.flags & PlayerUID::FlagUuid) != (second.flags & PlayerUID::FlagUuid))
        return 0;
    if ((first.flags & PlayerUID::FlagUuid) != 0)
        return std::memcmp(first.uuid.data, second.uuid.data, sizeof(first.uuid.data)) == 0;
    return std::memcmp(&first, &second, sizeof(PlayerUID)) == 0;
}

bool CProfile::AllowedToPlayMultiplayer(int quadrant)
{
    return IsSignedIn(quadrant);
}

void CProfile::AllowedPlayerCreatedContent(int quadrant, bool singlePlayer, int* allowed,
                                           int* communicationAllowed)
{
    const bool permitted = singlePlayer ? IsSignedIn(quadrant) : true;
    if (allowed != nullptr)
        *allowed = permitted ? 1 : 0;
    if (communicationAllowed != nullptr)
        *communicationAllowed = permitted ? 1 : 0;
}

bool CProfile::CanViewPlayerCreatedContent(int quadrant, bool, PlayerUID*, unsigned int)
{
    return IsSignedIn(quadrant);
}

bool CProfile::GetProfileAvatar(int, AvatarHandler, void*)
{
    return false;
}

void CProfile::CancelProfileAvatarRequest()
{}

void CProfile::SetGetStringFunc(GetStringHandler handler)
{
    mGetStringHandler = handler;
}

void CProfile::SetPlayerListTitleID(int titleId)
{
    mPlayerListTitleId = titleId;
}

void CProfile::SetFatalTrophyErrorID(int stringId)
{
    mFatalTrophyErrorId = stringId;
}

int CProfile::GetPrimaryPad()
{
    return mPrimaryPad;
}

void CProfile::SetPrimaryPad(int pad)
{
    if (pad >= 0 && pad < 4)
        mPrimaryPad = pad;
}

void CProfile::ClearGameUsers()
{
    for (int quadrant = 1; quadrant < 4; ++quadrant)
        SignOutUser(quadrant);
}

wchar_t* CProfile::GetMiiName(int quadrant)
{
    static wchar_t empty[] = L"";
    return IsSignedIn(quadrant) ? mProfiles[quadrant].name : empty;
}

wchar_t* CProfile::GetGamertag(int quadrant)
{
    return GetMiiName(quadrant);
}

std::wstring CProfile::GetDisplayName(int quadrant)
{
    return IsSignedIn(quadrant) ? std::wstring(mProfiles[quadrant].name) : std::wstring();
}

char* CProfile::GetNetworkAccountID()
{
    return mNetworkAccountId;
}

void CProfile::SetSignInChangeCallback(SignInChangeHandler handler, void* context)
{
    mSignInChangeHandler = handler;
    mSignInChangeContext = context;
}

void CProfile::SetSignInChoicesComplete(bool accepted, int choice, int extra)
{
    mSignInChoicesAccepted = accepted;
    mSignInChoice = choice;
    mSignInChoiceExtra = extra;
    mSignInChoicesPending = true;
}

void CProfile::SetNotificationsCallback(NotificationsHandler handler, void* context)
{
    mNotificationsHandler = handler;
    mNotificationsContext = context;
}

bool CProfile::RegionIsNorthAmerica()
{
    return false;
}

bool CProfile::LocaleIsUSorCanada()
{
    return false;
}

int CProfile::GetLiveConnectionStatus()
{
    return 0;
}

bool CProfile::IsSystemUIDisplayed()
{
    return false;
}

void CProfile::SetProfileReadErrorCallback(ProfileReadErrorHandler handler, void* context)
{
    mProfileReadErrorHandler = handler;
    mProfileReadErrorContext = context;
}

void CProfile::ResetProfileProcessState()
{
    mProfileProcessState = eProfileProcessState_Idle;
}

void CProfile::Tick()
{
    if (mSignInChoicesPending)
    {
        mSignInChoicesPending = false;
        if (mSignInUIHandler != nullptr)
            mSignInUIHandler(mSignInUIContext, mSignInChoicesAccepted, mSignInChoice, mSignInChoiceExtra);
        if (mSignInChoicesHandler != nullptr)
            mSignInChoicesHandler(mSignInChoicesAccepted ? mSignInChoice : -1);
        mSignInUIHandler = nullptr;
        mSignInUIContext = nullptr;
    }
    CheckForSignInChange();
}

void CProfile::RegisterAward(int achievementId, int registrationId, eAwardType, int callbackValue,
                              int callbackContext)
{
    if (achievementId < 0 || achievementId >= kAwardCount)
        return;
    AwardRegistration& registration = mAwardRegistrations[achievementId];
    registration.registrationId = registrationId;
    registration.callbackValue = callbackValue;
    registration.callbackContext = callbackContext;
}

int CProfile::GetAwardId(int achievementId)
{
    return achievementId >= 0 && achievementId < kAwardCount ? achievementId : -1;
}

eAwardType CProfile::GetAwardType(int)
{
    return eAwardType_None;
}

bool CProfile::CanBeAwarded(int, int)
{
    return false;
}

void CProfile::Award(int, int, bool)
{}

bool CProfile::IsAwardsFlagSet(int, int)
{
    return false;
}

void CProfile::SetOnAwardHandler(AwardHandler handler, void* context)
{
    mAwardHandler = handler;
    mAwardContext = context;
}

void CProfile::Terminate()
{
    for (int quadrant = 0; quadrant < 4; ++quadrant)
        SignOutUser(quadrant);
    mSignInChoicesPending = false;
    mSignInUIHandler = nullptr;
    mSignInUIContext = nullptr;
    mSignInChoicesHandler = nullptr;
    ResetProfileProcessState();
    AwardManagerOnDestroy();
}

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

void CProfile::SetFriendPresenceChangeCallback(FriendPresenceHandler handler, void* context)
{
    mFriendPresenceHandler = handler;
    mFriendPresenceContext = context;
}

void CProfile::SetRichPresenceGetStringCallback(RichPresenceStringHandler handler)
{
    mRichPresenceStringHandler = handler;
}

void CProfile::SetFriendPresenceOnline(bool)
{
    mFriendPresenceOnline = false;
}

void CProfile::SetNetworkStatus(bool)
{
    mNetworkStatus = false;
    mNetworkAvailable = false;
    mFriendPresenceOnline = false;
}

void CProfile::SetNetworkStatusWithoutSigninChange(bool)
{
    mNetworkStatus = false;
    mNetworkAvailable = false;
    mFriendPresenceOnline = false;
}

void CProfile::TryToConnectOnline()
{}

unsigned int CProfile::GetSignedInUsersMask()
{
    return mSignedInUsersMask;
}

void CProfile::RefreshChatAndContentRestrictions(ProfileReadErrorHandler, void*)
{}

bool CProfile::GetChatAndContentRestrictions(int, bool, bool* chatRestricted,
                                                     bool* contentRestricted, int* age)
{
    if (chatRestricted != nullptr)
        *chatRestricted = false;
    if (contentRestricted != nullptr)
        *contentRestricted = false;
    if (age != nullptr)
        *age = 0;
    return true;
}

void CProfile::SetServiceID(char* serviceId)
{
    mServiceId = serviceId;
}

void CProfile::HandleNetworkTicket(int, void*)
{}

void CProfile::SetMinimumAge(int age)
{
    mMinimumAge = age;
}

unsigned int CProfile::getUserID(int quadrant)
{
    return IsSignedIn(quadrant) ? static_cast<unsigned int>(quadrant + 1) : 0;
}

int CProfile::getQuadrant(ACTUuid& uuid)
{
    for (int quadrant = 0; quadrant < 4; ++quadrant)
    {
        if (IsSignedIn(quadrant)
            && std::memcmp(mProfiles[quadrant].uuid.data, uuid.data, sizeof(uuid.data)) == 0)
            return quadrant;
    }
    return -1;
}

void CProfile::SetSignInChoicesCallback(SignInChoicesHandler handler)
{
    mSignInChoicesHandler = handler;
}

bool CProfile::IsHasAchievementsFile(int)
{
    return false;
}

void CProfile::SetSignInChange(bool changed)
{
    mSignInChange = changed;
}

bool CProfile::GetChatAndContentRestrictions(int, bool* chatRestricted, bool* contentRestricted, int* age)
{
    if (chatRestricted != nullptr)
        *chatRestricted = false;
    if (contentRestricted != nullptr)
        *contentRestricted = false;
    if (age != nullptr)
        *age = 0;
    return true;
}

void CProfile::CheckForSignInChange()
{
    if (!mSignInChange)
        return;
    mSignInChange = false;
    CallSignInChangeCallback(mPrimaryPlayerChanged);
}

bool CProfile::GetSignInChange()
{
    return mSignInChange;
}

bool CProfile::PrimaryPlayerChanged()
{
    return mPrimaryPlayerChanged;
}

bool CProfile::PrimaryPlayerHasSignedOutDialogBox(bool)
{
    return false;
}

void CProfile::SetProfileProcessState(EProfileProcessState state)
{
    mProfileProcessState = state;
}

bool CProfile::IsValidPlayer(int quadrant)
{
    return IsSignedIn(quadrant);
}

int CProfile::GetSlotId(int quadrant)
{
    return IsSignedIn(quadrant) ? quadrant + 1 : 0;
}

const wchar_t* CProfile::getStringFromID(int stringId)
{
    if (mGetStringHandler != nullptr)
    {
        const wchar_t* text = mGetStringHandler(stringId);
        if (text != nullptr)
            return text;
    }
    return L"";
}

void CProfile::CreatePresenceString(int, std::wstring& text)
{
    text.clear();
}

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

void CProfile::SetLeaderboardDisable(bool disabled)
{
    mLeaderboardDisable = disabled;
}

void CProfile::CallSignInChangeCallback(bool primaryChanged)
{
    if (mSignInChangeHandler != nullptr)
        mSignInChangeHandler(mSignInChangeContext, primaryChanged, mSignedInUsersMask);
}

bool CProfile::AddAwardManagerTask(CAchievements*)
{
    return false;
}

int CProfile::GetRegistrationId(int achievementId) const
{
    return achievementId >= 0 && achievementId < kAwardCount
        ? mAwardRegistrations[achievementId].registrationId : -1;
}

void CProfile::OnSignout(int)
{}

void CProfile::OnSignin(int)
{}

CAchievements* CProfile::getAchievements(int)
{
    return nullptr;
}

CAchievements* CProfile::getAchievementsByPad(int quadrant) const
{
    return ValidQuadrant(quadrant) ? mAchievementsByPad[quadrant] : nullptr;
}

bool CProfile::callAwardManagerCallback(int, int) const
{
    return false;
}

CAchievements* CProfile::nextAwardManagerTask()
{
    return nullptr;
}

void CProfile::EnterInitSaveDirCS()
{
    EnterCriticalSection(&mInitSaveDirCriticalSection);
}

void CProfile::LeaveInitSaveDirCS()
{
    LeaveCriticalSection(&mInitSaveDirCriticalSection);
}

bool CProfile::initSaveDirectory(unsigned char)
{
    return false;
}

void CProfile::readAwardManagerFile(CAchievements*)
{}

void CProfile::writeAwardManagerFile(CAchievements*)
{}

int CProfile::AwardManagerThreadProc(void*)
{
    return 0;
}

void CProfile::AwardManagerOnCreate()
{}

void CProfile::AwardManagerTick()
{}

void CProfile::AwardManagerOnDestroy()
{}

int CProfile::CreateAvatarTexture(int)
{ return {}; }

std::wstring CProfile::LocalPlayerName()
{
    return L"Player";
}

void CProfile::SetPlayerName(const std::wstring& name)
{
    std::wstring trimmed = name;
    size_t first = 0;
    while (first < trimmed.size() && trimmed[first] == L' ')
        ++first;
    while (trimmed.size() > first && trimmed.back() == L' ')
        trimmed.pop_back();
    trimmed.erase(0, first);
    if (trimmed.empty())
        trimmed = L"Player";
    if (trimmed.size() > kMaxPlayerNameLength)
        trimmed.resize(kMaxPlayerNameLength);
    mPlayerName = trimmed;
}

void CProfile::ProfilePickerClosed(int pad, const PcPlayerProfile*)
{
    if (pad == mPickerPad)
    {
        mPickerPad = -1;
        SetSignInChoicesComplete(false, -1, pad);
    }
}

ACTUuid CProfile::LocalPlayerUuid(const std::wstring& name)
{
    unsigned long long high = 0x6c62272e07bb0142ULL;
    unsigned long long low = 0x62b821756295c58dULL;
    for (std::wstring::size_type index = 0; index < name.size(); ++index)
    {
        low ^= static_cast<unsigned int>(name[index]);
        MultiplyFnv128(high, low);
    }
    ACTUuid result = {};
    for (int index = 0; index < 8; ++index)
    {
        result.data[index] = static_cast<unsigned char>(high >> (56 - index * 8));
        result.data[index + 8] = static_cast<unsigned char>(low >> (56 - index * 8));
    }
    return result;
}


CProfile::CONTEXTVAL::CONTEXTVAL()
    : std::unordered_map<int, int>(11)
{
}

CProfile::PROFILE_DETAILS::PROFILE_DETAILS()
    : signedIn(false), signingIn(false), onlineAccount(false), state(0)
{
    std::memset(&uuid, 0, sizeof(uuid));
    std::memset(name, 0, sizeof(name));
}
