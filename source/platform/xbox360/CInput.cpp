#include "platform/xbox360/CInput.hpp"

#include <math.h>
#include <string.h>

int XEnableGuestSignin(int enable)
{
    (void)enable;
    return 0;
}

CInput* g_pInputInstance = NULL;
CInput* g_pInput = new CInput();

namespace
{
const unsigned int kStickThresholdScale = 32767;

struct ButtonMapping
{
    unsigned short native;
    unsigned int mapped;
};

const ButtonMapping kButtonMappings[] = {
    {xbox360::ButtonA, 1u << 0},
    {xbox360::ButtonB, 1u << 1},
    {xbox360::ButtonX, 1u << 2},
    {xbox360::ButtonY, 1u << 3},
    {xbox360::ButtonStart, 1u << 4},
    {xbox360::ButtonBack, 1u << 5},
    {xbox360::ButtonRightShoulder, 1u << 6},
    {xbox360::ButtonLeftShoulder, 1u << 7},
    {xbox360::ButtonRightStick, 1u << 8},
    {xbox360::ButtonLeftStick, 1u << 9},
    {xbox360::ButtonDpadUp, 1u << 10},
    {xbox360::ButtonDpadDown, 1u << 11},
    {xbox360::ButtonDpadLeft, 1u << 12},
    {xbox360::ButtonDpadRight, 1u << 13}};

bool OnlyOneBitSet(unsigned int value)
{
    return value != 0 && (value & (value - 1)) == 0;
}

int StickRaw(float value)
{
    if (value < -1.0f)
        value = -1.0f;
    if (value > 1.0f)
        value = 1.0f;
    return static_cast<int>(value * kStickThresholdScale);
}

unsigned char TriggerValue(float value)
{
    if (value <= 0.0f)
        return 0;
    if (value >= 1.0f)
        return 255;
    return static_cast<unsigned char>(value * 255.0f + 0.5f);
}
}

CInput::CInput()
    : m_controllerCount(0), m_deadzone(10000), m_maximumInput(10000), m_movementRange(0x7fff),
      m_movementSpan(0x58ef), m_mapsReady(false), m_initialised(false), m_localMultiplayer(false),
      m_circleCrossSwapped(false), m_initialRepeatDelay(0.5f), m_repeatDelay(0.8f), m_lastTick(0),
      m_lastInputPad(-1)
{
    g_pInputInstance = this;
    m_controllerConfiguration[0] = 0;
    m_controllerConfiguration[1] = 0;
    m_controllerConfiguration[2] = 0;
    for (int pad = 0; pad < kMaxPads; ++pad)
    {
        m_padRemap[pad] = pad;
        m_menuDisplayed[pad] = 0;
        ClearPad(m_pads[pad]);
        m_pads[pad].sensitivity = 1.0f;
        m_pads[pad].leftXSource = &m_pads[pad].leftX;
        m_pads[pad].leftYSource = &m_pads[pad].leftY;
        m_pads[pad].rightXSource = &m_pads[pad].rightX;
        m_pads[pad].rightYSource = &m_pads[pad].rightY;
        m_pads[pad].leftTriggerSource = &m_pads[pad].leftTrigger;
        m_pads[pad].rightTriggerSource = &m_pads[pad].rightTrigger;
        m_pads[pad].lockedController = -1;
    }
}

CInput::~CInput()
{
    m_input.Shutdown();
    if (g_pInputInstance == this)
        g_pInputInstance = NULL;
    if (g_pInput == this)
        g_pInput = NULL;
}

void CInput::ClearPad(PadState& pad)
{
    pad.connected = false;
    pad.rawValue = 0;
    pad.previousValue = 0;
    pad.pressedValue = 0;
    pad.releasedValue = 0;
    pad.fakeValue = 0;
    pad.fakeTimer = 0;
    pad.leftX = 0.0f;
    pad.leftY = 0.0f;
    pad.rightX = 0.0f;
    pad.rightY = 0.0f;
    pad.leftTrigger = 0;
    pad.rightTrigger = 0;
    for (int button = 0; button < kButtonCount; ++button)
    {
        pad.heldTime[button] = 0.0f;
        pad.repeatTime[button] = 0.0f;
        pad.repeated[button] = false;
    }
    pad.idleStart = GetTickCount();
}

void CInput::Initialise(int controllerCount, unsigned char gameMapCount, unsigned char menuMapCount)
{
    m_input.Initialize();
    if (controllerCount < 0)
        controllerCount = 0;
    if (controllerCount > static_cast<int>(kMaxPads))
        controllerCount = static_cast<int>(kMaxPads);
    m_controllerCount = static_cast<unsigned int>(controllerCount);
    m_controllerConfiguration[0] = static_cast<unsigned char>(m_controllerCount);
    m_controllerConfiguration[1] = gameMapCount;
    m_controllerConfiguration[2] = menuMapCount;
    m_mapsReady = false;
    m_lastTick = GetTickCount();
    for (int pad = 0; pad < kMaxPads; ++pad)
    {
        m_padRemap[pad] = pad;
        m_menuDisplayed[pad] = 0;
        ClearPad(m_pads[pad]);
        m_pads[pad].sensitivity = 1.0f;
        m_pads[pad].leftXSource = &m_pads[pad].leftX;
        m_pads[pad].leftYSource = &m_pads[pad].leftY;
        m_pads[pad].rightXSource = &m_pads[pad].rightX;
        m_pads[pad].rightYSource = &m_pads[pad].rightY;
        m_pads[pad].leftTriggerSource = &m_pads[pad].leftTrigger;
        m_pads[pad].rightTriggerSource = &m_pads[pad].rightTrigger;
        for (unsigned int map = 0; map < kMaxMaps; ++map)
        {
            m_pads[pad].gameMaps[map] = 0;
            m_pads[pad].alternateMaps[map] = 0;
        }
    }
    m_initialised = true;
}

bool CInput::RemapPad(int& pad) const
{
    if (pad < 0)
        return false;
    if (pad < kMaxPads)
    {
        if (m_padRemap[pad] >= 0 && m_padRemap[pad] < kMaxPads)
            pad = m_padRemap[pad];
        return true;
    }
    if (pad < static_cast<int>(kMaxPads * 2))
    {
        pad -= kMaxPads;
        return true;
    }
    return false;
}

void CInput::ReadPad(int pad, bool connected, const xbox360::ControllerState& state)
{
    PadState& target = m_pads[pad];
    const unsigned int previousRaw = target.rawValue;
    target.previousValue = previousRaw;
    target.rawValue = connected ? target.fakeValue : 0;
    if (target.fakeTimer != 0)
    {
        --target.fakeTimer;
        if (target.fakeTimer == 0)
            target.fakeValue = 0;
    }

    const bool wasConnected = target.connected;
    target.connected = connected;
    if (!connected)
    {
        target.leftX = 0.0f;
        target.leftY = 0.0f;
        target.rightX = 0.0f;
        target.rightY = 0.0f;
        target.leftTrigger = 0;
        target.rightTrigger = 0;
        target.rawValue = 0;
    }
    else
    {
        for (unsigned int index = 0; index < sizeof(kButtonMappings) / sizeof(kButtonMappings[0]); ++index)
        {
            if ((state.buttons & kButtonMappings[index].native) != 0)
                target.rawValue |= kButtonMappings[index].mapped;
        }
        const int leftX = StickRaw(state.leftX);
        const int leftY = StickRaw(state.leftY);
        const int rightX = StickRaw(state.rightX);
        const int rightY = StickRaw(state.rightY);
        const int threshold = static_cast<int>(m_maximumInput);
        if (leftX > threshold)
            target.rawValue |= 1u << 14;
        if (leftX < -threshold)
            target.rawValue |= 1u << 15;
        if (rightX > threshold)
            target.rawValue |= 1u << 16;
        if (rightX < -threshold)
            target.rawValue |= 1u << 17;
        if (rightY < -threshold)
            target.rawValue |= 1u << 18;
        if (rightY > threshold)
            target.rawValue |= 1u << 19;
        if (leftY < -threshold)
            target.rawValue |= 1u << 20;
        if (leftY > threshold)
            target.rawValue |= 1u << 21;
        const unsigned char leftTrigger = TriggerValue(state.leftTrigger);
        const unsigned char rightTrigger = TriggerValue(state.rightTrigger);
        if (leftTrigger != 0)
            target.rawValue |= 1u << 23;
        if (rightTrigger != 0)
            target.rawValue |= 1u << 22;
        target.leftX = state.leftX;
        target.leftY = state.leftY;
        target.rightX = state.rightX;
        target.rightY = state.rightY;
        target.leftTrigger = leftTrigger;
        target.rightTrigger = rightTrigger;
    }

    if (!target.connected && wasConnected)
    {
        target.pressedValue = 0;
        target.releasedValue = previousRaw;
        target.rawValue = 0;
    }
    else
    {
        target.pressedValue = target.rawValue & ~previousRaw;
        target.releasedValue = previousRaw & ~target.rawValue;
    }

    if (target.pressedValue != 0 || target.releasedValue != 0)
    {
        m_lastInputPad = pad;
        target.idleStart = GetTickCount();
    }
}

void CInput::Tick()
{
    if (!m_initialised)
        return;
    const unsigned int now = GetTickCount();
    const float deltaSeconds = static_cast<float>(now - m_lastTick) / 1000.0f;
    m_lastTick = now;

    unsigned int connectedCount = 0;
    for (int pad = 0; pad < static_cast<int>(kMaxPads); ++pad)
    {
        xbox360::ControllerState state;
        const bool connected = m_input.PollState(static_cast<unsigned int>(pad), state).Succeeded() && state.connected;
        ReadPad(pad, connected, state);
        if (m_pads[pad].connected)
            ++connectedCount;

        for (int button = 0; button < kButtonCount; ++button)
        {
            const unsigned int mask = 1u << button;
            if ((m_pads[pad].pressedValue & mask) != 0)
            {
                m_pads[pad].heldTime[button] = 0.0f;
                m_pads[pad].repeatTime[button] = 0.0f;
                m_pads[pad].repeated[button] = false;
            }
            else if ((m_pads[pad].rawValue & mask) != 0)
            {
                m_pads[pad].heldTime[button] += deltaSeconds;
            }
            else
            {
                m_pads[pad].heldTime[button] = 0.0f;
                m_pads[pad].repeatTime[button] = 0.0f;
                m_pads[pad].repeated[button] = false;
            }
        }
    }
    m_controllerCount = connectedCount;
}

void CInput::SetDeadzoneAndMovementRange(unsigned int deadzone, unsigned int maximum, unsigned int movementRange)
{
    m_deadzone = deadzone;
    m_maximumInput = maximum;
    m_movementRange = movementRange;
    m_movementSpan = movementRange > deadzone ? movementRange - deadzone : 0;
}

void CInput::SetGameControllerTypeJoypadMaps(int, unsigned char map, unsigned int value)
{
    if (map >= kMaxMaps)
        return;
    // Xbox controllers share one layout, so both map sets receive the binding.
    for (int pad = 0; pad < kMaxPads; ++pad)
    {
        m_pads[pad].gameMaps[map] = value;
        m_pads[pad].alternateMaps[map] = value;
    }
}

void CInput::SetGameJoypadMaps(int pad, unsigned char map, unsigned int value)
{
    int mapped = pad;
    if (map >= kMaxMaps || !RemapPad(mapped))
        return;
    m_pads[mapped].gameMaps[map] = value;
    m_pads[mapped].alternateMaps[map] = value;
}

unsigned int CInput::GetGameJoypadMaps(int pad, unsigned char map)
{
    int mapped = pad;
    if (map >= kMaxMaps || !RemapPad(mapped))
        return 0;
    return m_pads[mapped].gameMaps[map];
}

void CInput::SetJoypadMapArraySetupComplete()
{
    m_mapsReady = true;
}

void CInput::SetJoypadSensitivity(int pad, float sensitivity)
{
    int mapped = pad;
    if (RemapPad(mapped))
        m_pads[mapped].sensitivity = sensitivity;
}

unsigned int CInput::MapValue(int pad, unsigned char map) const
{
    int mapped = pad;
    if (map >= kMaxMaps || !RemapPad(mapped))
        return 0;
    return m_pads[mapped].rawValue & m_pads[mapped].gameMaps[map];
}

bool CInput::AllowInput(int pad, unsigned char map, unsigned int value) const
{
    int mapped = pad;
    if (value == 0 || map >= kMaxMaps || !RemapPad(mapped))
        return false;
    const unsigned int mapping = m_pads[mapped].gameMaps[map];
    if (value != mapping)
        return false;
    if (OnlyOneBitSet(mapping))
    {
        for (unsigned char other = m_controllerConfiguration[2] + 1; other < m_controllerConfiguration[1]; ++other)
        {
            if (other >= kMaxMaps)
                break;
            const unsigned int otherMapping = m_pads[mapped].gameMaps[other];
            if (!OnlyOneBitSet(otherMapping) && (mapping & otherMapping) != 0
                && (m_pads[mapped].rawValue & otherMapping) == otherMapping)
            {
                return false;
            }
        }
    }
    return true;
}

unsigned int CInput::GetValue(int pad, unsigned char map, bool repeated)
{
    int mapped = pad;
    if (!RemapPad(mapped) || (pad >= 0 && pad < kMaxPads && m_menuDisplayed[pad]
                              && map > m_controllerConfiguration[2]))
        return 0;
    unsigned int value = MapValue(pad, map);
    if (map > m_controllerConfiguration[2] && !AllowInput(pad, map, value))
        return 0;
    if (!repeated || value == 0)
        return value;

    int button = 0;
    unsigned int buttons = value;
    while ((buttons & 1) == 0)
    {
        ++button;
        buttons >>= 1;
    }
    if (button >= kButtonCount)
        return 0;
    float& held = m_pads[mapped].heldTime[button];
    float& nextRepeat = m_pads[mapped].repeatTime[button];
    bool& repeatedOnce = m_pads[mapped].repeated[button];
    if (held >= m_initialRepeatDelay)
    {
        if (nextRepeat == 0.0f)
        {
            nextRepeat = held;
            return value;
        }
        if (held - nextRepeat > m_repeatDelay)
        {
            nextRepeat = held;
            return value;
        }
    }
    else if (!repeatedOnce)
    {
        repeatedOnce = true;
        return value;
    }
    return 0;
}

void CInput::SetFakePadValue(int pad, unsigned char map)
{
    int mapped = pad;
    if (map >= kMaxMaps || !RemapPad(mapped))
        return;
    m_pads[mapped].fakeValue |= m_pads[mapped].gameMaps[map];
    m_pads[mapped].fakeTimer = 10;
}

bool CInput::ButtonPressed(int pad, unsigned char map, unsigned int mask)
{
    int mapped = pad;
    if (!RemapPad(mapped))
        return false;
    if (map == 0xff)
        return m_pads[mapped].pressedValue != 0;
    if (map >= kMaxMaps)
        return false;
    if (map <= m_controllerConfiguration[2])
        return (m_pads[mapped].pressedValue & m_pads[mapped].gameMaps[map]) != 0;
    if (pad < kMaxPads && m_menuDisplayed[pad])
        return false;
    unsigned int value = m_pads[mapped].pressedValue & m_pads[mapped].gameMaps[map];
    if (value != 0 && !OnlyOneBitSet(m_pads[mapped].gameMaps[map]) && (m_pads[mapped].rawValue & mask) != 0)
        value |= mask;
    return value == m_pads[mapped].gameMaps[map] && AllowInput(pad, map, value);
}

bool CInput::ButtonReleased(int pad, unsigned char map)
{
    int mapped = pad;
    if (map >= kMaxMaps || !RemapPad(mapped))
        return false;
    if (pad < kMaxPads && m_menuDisplayed[pad] && map > m_controllerConfiguration[2])
        return false;
    return (m_pads[mapped].releasedValue & m_pads[mapped].gameMaps[map]) != 0;
}

bool CInput::ButtonDown(int pad, unsigned char map)
{
    int mapped = pad;
    if (!RemapPad(mapped))
        return false;
    if (map == 0xff)
        return m_pads[mapped].rawValue != 0;
    if (map >= kMaxMaps)
        return false;
    if (pad < kMaxPads && m_menuDisplayed[pad] && map > m_controllerConfiguration[2])
        return false;
    const unsigned int mapping = m_pads[mapped].gameMaps[map];
    const unsigned int value = m_pads[mapped].rawValue & mapping;
    if (map <= m_controllerConfiguration[2])
        return value != 0;
    return value == mapping && AllowInput(pad, map, value);
}

void CInput::SetJoypadStickAxisMap(int pad, unsigned int destination, unsigned int source)
{
    int mapped = pad;
    if (!RemapPad(mapped))
        return;
    float* sourceValue = NULL;
    if (source == 0)
        sourceValue = &m_pads[mapped].rightX;
    else if (source == 1)
        sourceValue = &m_pads[mapped].rightY;
    else if (source == 2)
        sourceValue = &m_pads[mapped].leftX;
    else if (source == 3)
        sourceValue = &m_pads[mapped].leftY;
    if (destination == 0)
        m_pads[mapped].leftXSource = sourceValue;
    else if (destination == 1)
        m_pads[mapped].leftYSource = sourceValue;
    else if (destination == 2)
        m_pads[mapped].rightXSource = sourceValue;
    else if (destination == 3)
        m_pads[mapped].rightYSource = sourceValue;
}

void CInput::SetJoypadStickTriggerMap(int pad, unsigned int destination, unsigned int source)
{
    int mapped = pad;
    if (!RemapPad(mapped))
        return;
    unsigned char* sourceValue = NULL;
    if (source == 0)
        sourceValue = &m_pads[mapped].leftTrigger;
    else if (source == 1)
        sourceValue = &m_pads[mapped].rightTrigger;
    if (destination == 0)
        m_pads[mapped].leftTriggerSource = sourceValue;
    else if (destination == 1)
        m_pads[mapped].rightTriggerSource = sourceValue;
}

void CInput::SetKeyRepeatRate(float initialDelay, float repeatDelay)
{
    m_initialRepeatDelay = initialDelay;
    m_repeatDelay = repeatDelay;
}

void CInput::SetDebugSequence(const char* sequence, InputCallback callback, void* context)
{
    (void)sequence;
    (void)callback;
    (void)context;
}

double CInput::GetIdleSeconds(int pad)
{
    int mapped = pad;
    if (!RemapPad(mapped))
        return 0.0;
    const unsigned int now = GetTickCount();
    return static_cast<double>(now - m_pads[mapped].idleStart) / 1000.0;
}

unsigned char CInput::IsPadConnected(int pad)
{
    int mapped = pad;
    if (!RemapPad(mapped))
        return 0;
    return m_pads[mapped].connected ? 1 : 0;
}

void CInput::SetCircleCrossSwapped(bool swapped)
{
    m_circleCrossSwapped = swapped;
}

unsigned char CInput::IsCircleCrossSwapped()
{
    return m_circleCrossSwapped ? 1 : 0;
}

void CInput::MapTouchInput(int pad, unsigned int mask)
{
    (void)pad;
    (void)mask;
}

float CInput::GetJoypadStick_Menu_LX(int value)
{
    return GetJoypadStick_LX(value, false);
}

float CInput::GetJoypadStick_Menu_LY(int value)
{
    return GetJoypadStick_LY(value, false);
}

float CInput::GetJoypadStick_Menu_RX(int value)
{
    return GetJoypadStick_RX(value, false);
}

float CInput::GetJoypadStick_Menu_RY(int value)
{
    return GetJoypadStick_RY(value, false);
}

unsigned char CInput::GetJoypadLTrigger_Menu(int value)
{
    return GetJoypadLTrigger(value, false);
}

unsigned char CInput::GetJoypadRTrigger_Menu(int value)
{
    return GetJoypadRTrigger(value, false);
}

float CInput::GetJoypadStick_LX(int pad, bool checkMenu)
{
    int mapped = pad;
    if (!RemapPad(mapped) || (checkMenu && pad < kMaxPads && m_menuDisplayed[pad]))
        return 0.0f;
    return *m_pads[mapped].leftXSource * m_pads[mapped].sensitivity;
}

float CInput::GetJoypadStick_LY(int pad, bool checkMenu)
{
    int mapped = pad;
    if (!RemapPad(mapped) || (checkMenu && pad < kMaxPads && m_menuDisplayed[pad]))
        return 0.0f;
    return *m_pads[mapped].leftYSource * m_pads[mapped].sensitivity;
}

float CInput::GetJoypadStick_RX(int pad, bool checkMenu)
{
    int mapped = pad;
    if (!RemapPad(mapped) || (checkMenu && pad < kMaxPads && m_menuDisplayed[pad]))
        return 0.0f;
    return *m_pads[mapped].rightXSource * m_pads[mapped].sensitivity;
}

float CInput::GetJoypadStick_RY(int pad, bool checkMenu)
{
    int mapped = pad;
    if (!RemapPad(mapped) || (checkMenu && pad < kMaxPads && m_menuDisplayed[pad]))
        return 0.0f;
    return *m_pads[mapped].rightYSource * m_pads[mapped].sensitivity;
}

unsigned char CInput::GetJoypadLTrigger(int pad, bool raw)
{
    int mapped = pad;
    if (!RemapPad(mapped) || (raw && pad < kMaxPads && m_menuDisplayed[pad]))
        return 0;
    return *m_pads[mapped].leftTriggerSource;
}

unsigned char CInput::GetJoypadRTrigger(int pad, bool raw)
{
    int mapped = pad;
    if (!RemapPad(mapped) || (raw && pad < kMaxPads && m_menuDisplayed[pad]))
        return 0;
    return *m_pads[mapped].rightTriggerSource;
}

unsigned short* CInput::GetTouchPadData(int, ETouchType, bool)
{
    return NULL;
}

void CInput::SetMenuDisplayed(int pad, bool displayed)
{
    if (pad >= 0 && pad < kMaxPads)
        m_menuDisplayed[pad] = displayed ? 1 : 0;
}

unsigned int CInput::RequestKeyboard(const wchar_t*, const wchar_t*, unsigned int, unsigned int, KeyboardCallback, void*,
                                     EKeyboardMode)
{
    // No on-screen keyboard backend is present yet; callers must not treat this as accepted text.
    return 0;
}

void CInput::RequestErrorViewer(unsigned int, unsigned int, ErrorViewerCallback, void*)
{
}

void CInput::RequestErrorViewer(unsigned int, wchar_t*, wchar_t*, ErrorViewerCallback, void*)
{
}

void CInput::DestroyErrorViewer()
{
}

void CInput::DestroyKeyboard()
{
}

void CInput::GetText(wchar_t* text, int length)
{
    if (text != NULL && length > 0)
        text[0] = L'\0';
}

void CInput::SetLocalMultiplayer(bool enabled)
{
    m_localMultiplayer = enabled;
}

unsigned int CInput::IsLocalMultiplayerAvailable()
{
    return 1;
}

unsigned int CInput::UsingRemoteVita()
{
    return 0;
}

unsigned int CInput::VerifyStrings(wchar_t**, int, int (*)(void*, _STRING_VERIFY_RESPONSE*), void*)
{
    return 1;
}

void CInput::CancelQueuedVerifyStrings(int (*)(void*, _STRING_VERIFY_RESPONSE*), void*)
{
}

void CInput::CancelAllVerifyInProgress()
{
}

unsigned int CInput::LockPad(int pad, int controllerId)
{
    if (pad < 0 || pad >= kMaxPads || controllerId < 0 || controllerId >= kMaxPads)
        return 0;
    m_padRemap[controllerId] = pad;
    m_pads[pad].lockedController = controllerId;
    return 1;
}

int CInput::UnlockPad(int pad)
{
    if (pad < 0 || pad >= kMaxPads)
        return -1;
    int mapped = pad;
    if (!RemapPad(mapped))
        return -1;
    m_pads[mapped].lockedController = -1;
    m_padRemap[pad] = pad;
    return mapped + static_cast<int>(kMaxPads);
}

unsigned int CInput::IsPadLocked(int pad)
{
    int mapped = pad;
    return RemapPad(mapped) && m_pads[mapped].lockedController >= 0 ? 1 : 0;
}

int CInput::GetControllerID(int pad)
{
    int mapped = pad;
    if (!RemapPad(mapped))
        return -1;
    return m_pads[mapped].lockedController >= 0 ? m_pads[mapped].lockedController : pad;
}

unsigned char CInput::IsPadDRCController(int pad)
{
    int mapped = pad;
    return RemapPad(mapped) && mapped == 0 && m_pads[0].connected ? 1 : 0;
}

unsigned int CInput::IsPadClassicController(int)
{
    return 0;
}

unsigned char CInput::IsDRCConnected()
{
    return m_pads[0].connected ? 1 : 0;
}

void CInput::AcquiredForeground()
{
    m_lastTick = GetTickCount();
}
