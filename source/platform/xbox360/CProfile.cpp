#include "platform/xbox360/CProfile.hpp"

CProfile::CProfile()
{}

CProfile::~CProfile()
{}

void CProfile::Initialise(const void*, const void*, unsigned short, unsigned int, unsigned int, unsigned int*, int, unsigned int*)
{ return {}; }

int CProfile::GetLockedProfile()
{ return {}; }

void CProfile::SetLockedProfile(int)
{ return {}; }

bool CProfile::IsSignedIn(int)
{ return {}; }

bool CProfile::IsSignedInLive(int)
{ return {}; }

bool CProfile::IsSigningIn(int)
{ return {}; }

bool CProfile::IsGuest(int)
{ return {}; }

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
{ return {}; }

void CProfile::SetUserSigningIn(int, bool)
{ return {}; }

int CProfile::DisplayOfflineProfile(OfflineProfileHandler, void*, int)
{ return {}; }

void CProfile::RequestConvertOfflineToGuestUI(SignInUIHandler, void*, int)
{ return {}; }

void CProfile::SetPrimaryPlayerChanged(bool)
{ return {}; }

int CProfile::QuerySigninStatus()
{ return {}; }

void CProfile::GetXUID(int, PlayerUID*, bool)
{ return {}; }

int CProfile::AreXUIDSEqual(PlayerUID, PlayerUID)
{ return {}; }

bool CProfile::AllowedToPlayMultiplayer(int)
{ return {}; }

void CProfile::AllowedPlayerCreatedContent(int, bool, int*, int*)
{ return {}; }

bool CProfile::CanViewPlayerCreatedContent(int, bool, PlayerUID*, unsigned int)
{ return {}; }

bool CProfile::GetProfileAvatar(int, AvatarHandler, void*)
{ return {}; }

void CProfile::CancelProfileAvatarRequest()
{ return {}; }

void CProfile::SetGetStringFunc(GetStringHandler)
{ return {}; }

void CProfile::SetPlayerListTitleID(int)
{ return {}; }

void CProfile::SetFatalTrophyErrorID(int)
{ return {}; }

int CProfile::GetPrimaryPad()
{ return {}; }

void CProfile::SetPrimaryPad(int)
{ return {}; }

void CProfile::ClearGameUsers()
{ return {}; }

wchar_t* CProfile::GetMiiName(int)
{ return {}; }

wchar_t* CProfile::GetGamertag(int)
{ return {}; }

std::wstring CProfile::GetDisplayName(int)
{ return {}; }

char* CProfile::GetNetworkAccountID()
{ return {}; }

void CProfile::SetSignInChangeCallback(SignInChangeHandler, void*)
{ return {}; }

void CProfile::SetSignInChoicesComplete(bool, int, int)
{ return {}; }

void CProfile::SetNotificationsCallback(NotificationsHandler, void*)
{ return {}; }

bool CProfile::RegionIsNorthAmerica()
{ return {}; }

bool CProfile::LocaleIsUSorCanada()
{ return {}; }

int CProfile::GetLiveConnectionStatus()
{ return {}; }

bool CProfile::IsSystemUIDisplayed()
{ return {}; }

void CProfile::SetProfileReadErrorCallback(ProfileReadErrorHandler, void*)
{ return {}; }

void CProfile::ResetProfileProcessState()
{ return {}; }

void CProfile::Tick()
{ return {}; }

void CProfile::RegisterAward(int, int, eAwardType, int, int)
{ return {}; }

int CProfile::GetAwardId(int)
{ return {}; }

eAwardType CProfile::GetAwardType(int)
{ return {}; }

bool CProfile::CanBeAwarded(int, int)
{ return {}; }

void CProfile::Award(int, int, bool)
{ return {}; }

bool CProfile::IsAwardsFlagSet(int, int)
{ return {}; }

void CProfile::SetOnAwardHandler(AwardHandler, void*)
{ return {}; }

void CProfile::Terminate()
{ return {}; }

void CProfile::RichPresenceRegisterPresenceString(int, int)
{ return {}; }

void CProfile::RichPresenceRegisterContext(int, int)
{ return {}; }

void CProfile::RichPresenceRegisterContextString(int, int, int)
{ return {}; }

void CProfile::RichPresenceInit(int, int)
{ return {}; }

void CProfile::SetRichPresenceContextValue(int, int, int)
{ return {}; }

void CProfile::SetCurrentGameActivity(int, int, bool)
{ return {}; }

void CProfile::SetRichPresenceSettingFn(RichPresenceSettingHandler)
{ return {}; }

void CProfile::SetFriendPresenceChangeCallback(FriendPresenceHandler, void*)
{ return {}; }

void CProfile::SetRichPresenceGetStringCallback(RichPresenceStringHandler)
{ return {}; }

void CProfile::SetFriendPresenceOnline(bool)
{ return {}; }

void CProfile::SetNetworkStatus(bool)
{ return {}; }

void CProfile::SetNetworkStatusWithoutSigninChange(bool)
{ return {}; }

void CProfile::TryToConnectOnline()
{ return {}; }

unsigned int CProfile::GetSignedInUsersMask()
{ return {}; }

void CProfile::RefreshChatAndContentRestrictions(ProfileReadErrorHandler, void*)
{ return {}; }

bool CProfile::GetChatAndContentRestrictions(int, bool, bool*, bool*, int*)
{ return {}; }

void CProfile::SetServiceID(char*)
{ return {}; }

void CProfile::HandleNetworkTicket(int, void*)
{ return {}; }

void CProfile::SetMinimumAge(int)
{ return {}; }

unsigned int CProfile::getUserID(int)
{ return {}; }

int CProfile::getQuadrant(ACTUuid&)
{ return {}; }

void CProfile::SetSignInChoicesCallback(SignInChoicesHandler)
{ return {}; }

bool CProfile::IsHasAchievementsFile(int)
{ return {}; }

void CProfile::SetSignInChange(bool)
{ return {}; }

PlayerUID CProfile::QuadrantOfflineXUID(int)
{ return {}; }

PlayerUID CProfile::QuadrantOnlineXUID(int)
{ return {}; }

bool CProfile::GetChatAndContentRestrictions(int, bool*, bool*, int*)
{ return {}; }

void CProfile::CheckForSignInChange()
{ return {}; }

bool CProfile::GetSignInChange()
{ return {}; }

bool CProfile::PrimaryPlayerChanged()
{ return {}; }

bool CProfile::PrimaryPlayerHasSignedOutDialogBox(bool)
{ return {}; }

void CProfile::SetProfileProcessState(EProfileProcessState)
{ return {}; }

bool CProfile::IsValidPlayer(int)
{ return {}; }

int CProfile::GetSlotId(int)
{ return {}; }

const wchar_t* CProfile::getStringFromID(int)
{ return {}; }

void CProfile::CreatePresenceString(int, std::wstring&)
{ return {}; }

void CProfile::SetPresenceString(int)
{ return {}; }

void CProfile::RichPresenceOnCreate()
{ return {}; }

void CProfile::TickRichPresence()
{ return {}; }

void CProfile::DebugPrintf(const char*, ...)
{ return {}; }

void CProfile::SystemOnCreate()
{ return {}; }

void CProfile::SetLeaderboardDisable(bool)
{ return {}; }

void CProfile::CallSignInChangeCallback(bool)
{ return {}; }

bool CProfile::AddAwardManagerTask(CAchievements*)
{ return {}; }

int CProfile::GetRegistrationId(int)
{ return {}; }

void CProfile::OnSignout(int)
{ return {}; }

void CProfile::OnSignin(int)
{ return {}; }

CAchievements* CProfile::getAchievements(int)
{ return {}; }

CAchievements* CProfile::getAchievementsByPad(int)
{ return {}; }

bool CProfile::callAwardManagerCallback(int, int)
{ return {}; }

CAchievements* CProfile::nextAwardManagerTask()
{ return {}; }

void CProfile::EnterInitSaveDirCS()
{ return {}; }

void CProfile::LeaveInitSaveDirCS()
{ return {}; }

bool CProfile::initSaveDirectory(unsigned char)
{ return {}; }

void CProfile::readAwardManagerFile(CAchievements*)
{ return {}; }

void CProfile::writeAwardManagerFile(CAchievements*)
{ return {}; }

int CProfile::AwardManagerThreadProc(void*)
{ return {}; }

void CProfile::AwardManagerOnCreate()
{ return {}; }

void CProfile::AwardManagerTick()
{ return {}; }

void CProfile::AwardManagerOnDestroy()
{ return {}; }

int CProfile::CreateAvatarTexture(int)
{ return {}; }

std::wstring CProfile::LocalPlayerName()
{ return {}; }

void CProfile::SetPlayerName(const std::wstring& name)
{ return {}; }

void CProfile::ProfilePickerClosed(int pad, const PcPlayerProfile* chosen)
{ return {}; }

ACTUuid CProfile::LocalPlayerUuid(const std::wstring&)
{ return {}; }

