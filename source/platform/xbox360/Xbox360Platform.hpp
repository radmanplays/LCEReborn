#ifndef PLATFORM_XBOX360_XBOX360PLATFORM_HPP
#define PLATFORM_XBOX360_XBOX360PLATFORM_HPP

#include <stdint.h>

namespace xbox360
{
const unsigned int kControllerCount = 4;

enum ControllerButton
{
    ButtonDpadUp = 0x0001,
    ButtonDpadDown = 0x0002,
    ButtonDpadLeft = 0x0004,
    ButtonDpadRight = 0x0008,
    ButtonStart = 0x0010,
    ButtonBack = 0x0020,
    ButtonLeftStick = 0x0040,
    ButtonRightStick = 0x0080,
    ButtonLeftShoulder = 0x0100,
    ButtonRightShoulder = 0x0200,
    ButtonA = 0x1000,
    ButtonB = 0x2000,
    ButtonX = 0x4000,
    ButtonY = 0x8000
};

struct RawControllerState
{
    uint16_t buttons;
    uint8_t leftTrigger;
    uint8_t rightTrigger;
    int16_t leftX;
    int16_t leftY;
    int16_t rightX;
    int16_t rightY;
};

struct ControllerState
{
    ControllerState();

    bool connected;
    bool connectedThisFrame;
    bool disconnectedThisFrame;
    uint16_t buttons;
    float leftX;
    float leftY;
    float rightX;
    float rightY;
    float leftTrigger;
    float rightTrigger;
};

class ControllerStateMapper
{
public:
    ControllerStateMapper();

    bool Update(unsigned int slot, bool connected, const RawControllerState& raw, ControllerState& output);
    void Reset();

private:
    ControllerState m_previous[kControllerCount];
};

enum class Status
{
    Success,
    NotInitialized,
    AlreadyInitialized,
    InvalidArgument,
    Unsupported,
    NotFound,
    NoSpace,
    Disconnected,
    Timeout,
    IoError,
    NetworkError,
    OutOfMemory
};

struct Result
{
    Result(Status value = Status::Success, int nativeError = 0)
        : status(value), nativeError(nativeError)
    {
    }

    bool Succeeded() const { return status == Status::Success; }

    Status status;
    int nativeError;
};

class Subsystem
{
public:
    virtual ~Subsystem() {}
    // A failed initialization must release any partial resources it acquired.
    virtual Result Initialize() = 0;
    virtual void Shutdown() = 0;
};

enum class SubsystemId
{
    Memory,
    Threading,
    Filesystem,
    Storage,
    Graphics,
    Audio,
    Input,
    Networking,
    Count
};

class PlatformRuntime
{
public:
    PlatformRuntime();

    Result SetSubsystem(SubsystemId id, Subsystem* subsystem);
    Result Initialize();
    void Shutdown();
    bool IsInitialized() const { return m_initialized; }

private:
    static const unsigned int kSubsystemCount = static_cast<unsigned int>(SubsystemId::Count);
    Subsystem* m_subsystems[kSubsystemCount];
    unsigned int m_initializedCount;
    bool m_initialized;
};
}

#endif
