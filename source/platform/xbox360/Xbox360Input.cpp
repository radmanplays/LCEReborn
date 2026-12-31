#include "platform/xbox360/Xbox360Input.hpp"

#include <string.h>
#include <xtl.h>
#include <xinputdefs.h>

// The XDK declares this in a separate header that pulls in more than this unit needs.
DWORD XInputGetState(DWORD dwUserIndex, XINPUT_STATE* pState);

namespace xbox360
{
XboxInputService::XboxInputService() : m_initialized(false)
{
}

XboxInputService::~XboxInputService()
{
    Shutdown();
}

Result XboxInputService::Initialize()
{
    if (m_initialized)
        return Result(Status::AlreadyInitialized);
    m_mapper.Reset();
    m_initialized = true;
    return Result();
}

void XboxInputService::Shutdown()
{
    if (!m_initialized)
        return;
    m_mapper.Reset();
    m_initialized = false;
}

Result XboxInputService::PollController(unsigned int slot, RawControllerState& state, bool& connected)
{
    memset(&state, 0, sizeof(state));
    connected = false;

    if (!m_initialized)
        return Result(Status::NotInitialized);
    if (slot >= kControllerCount)
        return Result(Status::InvalidArgument);

    XINPUT_STATE native;
    memset(&native, 0, sizeof(native));
    if (XInputGetState(static_cast<DWORD>(slot), &native) != ERROR_SUCCESS)
        return Result();

    connected = true;
    state.buttons = native.Gamepad.wButtons;
    state.leftTrigger = native.Gamepad.bLeftTrigger;
    state.rightTrigger = native.Gamepad.bRightTrigger;
    state.leftX = native.Gamepad.sThumbLX;
    state.leftY = native.Gamepad.sThumbLY;
    state.rightX = native.Gamepad.sThumbRX;
    state.rightY = native.Gamepad.sThumbRY;
    return Result();
}

Result XboxInputService::PollState(unsigned int slot, ControllerState& state)
{
    if (!m_initialized)
        return Result(Status::NotInitialized);
    if (slot >= kControllerCount)
        return Result(Status::InvalidArgument);

    RawControllerState raw;
    bool connected = false;
    const Result result = PollController(slot, raw, connected);
    if (!result.Succeeded())
        return result;
    m_mapper.Update(slot, connected, raw, state);
    return Result();
}
}
