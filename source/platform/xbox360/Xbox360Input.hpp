#ifndef PLATFORM_XBOX360_XBOX360INPUT_HPP
#define PLATFORM_XBOX360_XBOX360INPUT_HPP

#include "platform/xbox360/Xbox360Platform.hpp"
#include "platform/xbox360/Xbox360Services.hpp"

namespace xbox360
{
class XboxInputService : public InputService
{
public:
    XboxInputService();
    virtual ~XboxInputService();

    virtual Result Initialize();
    virtual void Shutdown();
    virtual Result PollController(unsigned int slot, RawControllerState& state, bool& connected);

    // Polls XInput and returns the normalized state with connect/disconnect transitions.
    Result PollState(unsigned int slot, ControllerState& state);
    bool IsInitialized() const { return m_initialized; }

private:
    bool m_initialized;
    ControllerStateMapper m_mapper;
};
}

#endif
