#include "platform/xbox360/Xbox360Platform.hpp"

#include <math.h>
#include <string.h>

namespace xbox360
{
namespace
{
const float kStickMaximum = 32767.0f;
const float kLeftStickDeadzone = 7849.0f;
const float kRightStickDeadzone = 8689.0f;
const unsigned int kTriggerDeadzone = 30;

float ClampStickAxis(int16_t value)
{
    const float axis = static_cast<float>(value) / kStickMaximum;
    if (axis < -1.0f)
        return -1.0f;
    if (axis > 1.0f)
        return 1.0f;
    return axis;
}

void NormalizeStick(int16_t rawX, int16_t rawY, float deadzone, float& x, float& y)
{
    const float inputX = ClampStickAxis(rawX);
    const float inputY = ClampStickAxis(rawY);
    const float magnitude = sqrtf(inputX * inputX + inputY * inputY);
    if (magnitude <= deadzone / kStickMaximum || magnitude == 0.0f)
    {
        x = 0.0f;
        y = 0.0f;
        return;
    }

    const float maximum = 1.0f;
    const float boundedMagnitude = magnitude > maximum ? maximum : magnitude;
    float normalized = (boundedMagnitude - deadzone / kStickMaximum)
        / (maximum - deadzone / kStickMaximum);
    if (normalized > 1.0f)
        normalized = 1.0f;
    x = inputX / magnitude * normalized;
    y = inputY / magnitude * normalized;
}

float NormalizeTrigger(uint8_t raw)
{
    if (raw <= kTriggerDeadzone)
        return 0.0f;
    return static_cast<float>(raw - kTriggerDeadzone)
        / static_cast<float>(255 - kTriggerDeadzone);
}

ControllerState Convert(bool connected, bool connectedThisFrame, bool disconnectedThisFrame,
                        const RawControllerState& raw)
{
    ControllerState state;
    state.connected = connected;
    state.connectedThisFrame = connectedThisFrame;
    state.disconnectedThisFrame = disconnectedThisFrame;
    if (!connected)
        return state;

    state.buttons = raw.buttons;
    NormalizeStick(raw.leftX, raw.leftY, kLeftStickDeadzone, state.leftX, state.leftY);
    NormalizeStick(raw.rightX, raw.rightY, kRightStickDeadzone, state.rightX, state.rightY);
    state.leftTrigger = NormalizeTrigger(raw.leftTrigger);
    state.rightTrigger = NormalizeTrigger(raw.rightTrigger);
    return state;
}
}

ControllerState::ControllerState()
    : connected(false), connectedThisFrame(false), disconnectedThisFrame(false), buttons(0),
      leftX(0.0f), leftY(0.0f), rightX(0.0f), rightY(0.0f), leftTrigger(0.0f), rightTrigger(0.0f)
{
}

ControllerStateMapper::ControllerStateMapper()
{
    Reset();
}

bool ControllerStateMapper::Update(unsigned int slot, bool connected, const RawControllerState& raw,
                                   ControllerState& output)
{
    if (slot >= kControllerCount)
        return false;

    const bool wasConnected = m_previous[slot].connected;
    output = Convert(connected, connected && !wasConnected, !connected && wasConnected, raw);
    m_previous[slot] = output;
    return true;
}

void ControllerStateMapper::Reset()
{
    for (unsigned int i = 0; i < kControllerCount; ++i)
        m_previous[i] = ControllerState();
}

PlatformRuntime::PlatformRuntime() : m_initializedCount(0), m_initialized(false)
{
    for (unsigned int i = 0; i < kSubsystemCount; ++i)
        m_subsystems[i] = 0;
}

Result PlatformRuntime::SetSubsystem(SubsystemId id, Subsystem* subsystem)
{
    if (m_initialized)
        return Result(Status::AlreadyInitialized);
    const unsigned int index = static_cast<unsigned int>(id);
    if (index >= kSubsystemCount || subsystem == 0)
        return Result(Status::InvalidArgument);
    m_subsystems[index] = subsystem;
    return Result();
}

Result PlatformRuntime::Initialize()
{
    if (m_initialized)
        return Result(Status::AlreadyInitialized);
    for (unsigned int i = 0; i < kSubsystemCount; ++i)
    {
        if (m_subsystems[i] == 0)
            return Result(Status::InvalidArgument);
    }

    for (m_initializedCount = 0; m_initializedCount < kSubsystemCount; ++m_initializedCount)
    {
        const Result result = m_subsystems[m_initializedCount]->Initialize();
        if (!result.Succeeded())
        {
            Shutdown();
            return result;
        }
    }
    m_initialized = true;
    return Result();
}

void PlatformRuntime::Shutdown()
{
    while (m_initializedCount != 0)
    {
        --m_initializedCount;
        m_subsystems[m_initializedCount]->Shutdown();
    }
    m_initialized = false;
}
}
