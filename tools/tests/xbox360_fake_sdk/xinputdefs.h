#ifndef LCE_XBOX360_TESTS_FAKE_XINPUTDEFS_H
#define LCE_XBOX360_TESTS_FAKE_XINPUTDEFS_H

// Host test stand-in for the XDK's <xinputdefs.h>.
#include <xtl.h>

#define ERROR_SUCCESS 0L
#define ERROR_DEVICE_NOT_CONNECTED 0x48FL

struct XINPUT_GAMEPAD
{
    WORD wButtons;
    unsigned char bLeftTrigger;
    unsigned char bRightTrigger;
    short sThumbLX;
    short sThumbLY;
    short sThumbRX;
    short sThumbRY;
};

struct XINPUT_STATE
{
    DWORD dwPacketNumber;
    XINPUT_GAMEPAD Gamepad;
};

namespace fake_xinput
{
inline int* Connected()
{
    static int connected[4] = {0, 0, 0, 0};
    return connected;
}

inline XINPUT_STATE* States()
{
    static XINPUT_STATE states[4] = {};
    return states;
}

inline void SetController(int slot, int connected, WORD buttons, short leftX, short leftY, short rightX, short rightY,
                          unsigned char leftTrigger, unsigned char rightTrigger)
{
    Connected()[slot] = connected;
    XINPUT_STATE& state = States()[slot];
    state.dwPacketNumber = 0;
    state.Gamepad.wButtons = buttons;
    state.Gamepad.bLeftTrigger = leftTrigger;
    state.Gamepad.bRightTrigger = rightTrigger;
    state.Gamepad.sThumbLX = leftX;
    state.Gamepad.sThumbLY = leftY;
    state.Gamepad.sThumbRX = rightX;
    state.Gamepad.sThumbRY = rightY;
}

inline DWORD GetState(DWORD slot, XINPUT_STATE* state)
{
    if (slot >= 4 || !Connected()[slot])
        return ERROR_DEVICE_NOT_CONNECTED;
    *state = States()[slot];
    return ERROR_SUCCESS;
}
}

inline DWORD XInputGetState(DWORD dwUserIndex, XINPUT_STATE* pState)
{
    return fake_xinput::GetState(dwUserIndex, pState);
}

#endif
