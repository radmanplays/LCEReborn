#include "platform/xbox360/Xbox360Services.hpp"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string>
#include <vector>

namespace
{
class FakeSubsystem : public xbox360::Subsystem
{
public:
    FakeSubsystem(const char* name, std::vector<std::string>& calls, bool fail = false)
        : m_name(name), m_calls(calls), m_fail(fail)
    {
    }

    virtual xbox360::Result Initialize()
    {
        m_calls.push_back(std::string("init:") + m_name);
        return m_fail ? xbox360::Result(xbox360::Status::IoError, 17) : xbox360::Result();
    }

    virtual void Shutdown()
    {
        m_calls.push_back(std::string("stop:") + m_name);
    }

private:
    const char* m_name;
    std::vector<std::string>& m_calls;
    bool m_fail;
};

bool Near(float left, float right)
{
    return fabsf(left - right) < 0.0001f;
}

void TestControllerMapping()
{
    xbox360::ControllerStateMapper mapper;
    xbox360::ControllerState state;
    xbox360::RawControllerState raw = {};
    raw.buttons = xbox360::ButtonA | xbox360::ButtonDpadUp;
    raw.leftX = 7848;
    raw.leftY = 0;
    raw.rightX = 0;
    raw.rightY = 32767;
    raw.leftTrigger = 30;
    raw.rightTrigger = 255;

    assert(mapper.Update(0, true, raw, state));
    assert(state.connected && state.connectedThisFrame && !state.disconnectedThisFrame);
    assert(state.buttons == (xbox360::ButtonA | xbox360::ButtonDpadUp));
    assert(Near(state.leftX, 0.0f));
    assert(Near(state.rightY, 1.0f));
    assert(Near(state.leftTrigger, 0.0f));
    assert(Near(state.rightTrigger, 1.0f));

    raw.leftX = 7849;
    assert(mapper.Update(0, true, raw, state));
    assert(Near(state.leftX, 0.0f));
    raw.leftX = 7850;
    assert(mapper.Update(0, true, raw, state));
    assert(state.leftX > 0.0f);

    raw.leftX = 32767;
    raw.leftY = 0;
    raw.leftTrigger = 255;
    assert(mapper.Update(0, true, raw, state));
    assert(state.connected && !state.connectedThisFrame && !state.disconnectedThisFrame);
    assert(Near(state.leftX, 1.0f));
    assert(Near(state.leftY, 0.0f));
    assert(Near(state.leftTrigger, 1.0f));

    raw.leftX = -32768;
    raw.rightX = 32767;
    raw.rightY = 32767;
    assert(mapper.Update(0, true, raw, state));
    assert(Near(state.leftX, -1.0f));
    assert(Near(state.rightX * state.rightX + state.rightY * state.rightY, 1.0f));

    raw.buttons = xbox360::ButtonB;
    assert(mapper.Update(0, false, raw, state));
    assert(!state.connected && !state.connectedThisFrame && state.disconnectedThisFrame);
    assert(state.buttons == 0);
    assert(Near(state.leftX, 0.0f));
    assert(Near(state.leftTrigger, 0.0f));

    assert(mapper.Update(1, true, raw, state));
    assert(state.connectedThisFrame);
    assert(!mapper.Update(xbox360::kControllerCount, true, raw, state));
}

void TestRuntimeStartsAndStopsInOrder()
{
    std::vector<std::string> calls;
    FakeSubsystem services[] = {
        FakeSubsystem("memory", calls), FakeSubsystem("threads", calls),
        FakeSubsystem("filesystem", calls), FakeSubsystem("storage", calls),
        FakeSubsystem("graphics", calls), FakeSubsystem("audio", calls),
        FakeSubsystem("input", calls), FakeSubsystem("network", calls)
    };
    xbox360::PlatformRuntime runtime;
    for (unsigned int i = 0; i < static_cast<unsigned int>(xbox360::SubsystemId::Count); ++i)
        assert(runtime.SetSubsystem(static_cast<xbox360::SubsystemId>(i), &services[i]).Succeeded());
    assert(runtime.Initialize().Succeeded());
    assert(runtime.IsInitialized());
    assert(runtime.Initialize().status == xbox360::Status::AlreadyInitialized);
    runtime.Shutdown();
    assert(!runtime.IsInitialized());
    assert(calls.size() == 16);
    assert(calls.front() == "init:memory");
    assert(calls[7] == "init:network");
    assert(calls[8] == "stop:network");
    assert(calls.back() == "stop:memory");
}

void TestRuntimeRollsBackAfterFailure()
{
    std::vector<std::string> calls;
    FakeSubsystem services[] = {
        FakeSubsystem("memory", calls), FakeSubsystem("threads", calls),
        FakeSubsystem("filesystem", calls), FakeSubsystem("storage", calls),
        FakeSubsystem("graphics", calls), FakeSubsystem("audio", calls, true),
        FakeSubsystem("input", calls), FakeSubsystem("network", calls)
    };
    xbox360::PlatformRuntime runtime;
    for (unsigned int i = 0; i < static_cast<unsigned int>(xbox360::SubsystemId::Count); ++i)
        assert(runtime.SetSubsystem(static_cast<xbox360::SubsystemId>(i), &services[i]).Succeeded());
    const xbox360::Result result = runtime.Initialize();
    assert(result.status == xbox360::Status::IoError && result.nativeError == 17);
    assert(!runtime.IsInitialized());
    const char* expected[] = {
        "init:memory", "init:threads", "init:filesystem", "init:storage",
        "init:graphics", "init:audio", "stop:graphics", "stop:storage",
        "stop:filesystem", "stop:threads", "stop:memory"
    };
    assert(calls.size() == sizeof(expected) / sizeof(expected[0]));
    for (size_t i = 0; i < calls.size(); ++i)
        assert(calls[i] == expected[i]);
}

void TestRuntimeRejectsIncompleteConfiguration()
{
    std::vector<std::string> calls;
    FakeSubsystem memory("memory", calls);
    xbox360::PlatformRuntime runtime;
    assert(runtime.SetSubsystem(xbox360::SubsystemId::Memory, &memory).Succeeded());
    assert(runtime.Initialize().status == xbox360::Status::InvalidArgument);
    assert(calls.empty());
    assert(runtime.SetSubsystem(static_cast<xbox360::SubsystemId>(999), &memory).status
           == xbox360::Status::InvalidArgument);
    assert(runtime.SetSubsystem(xbox360::SubsystemId::Memory, 0).status
           == xbox360::Status::InvalidArgument);
}
}

int main()
{
    TestControllerMapping();
    TestRuntimeStartsAndStopsInOrder();
    TestRuntimeRollsBackAfterFailure();
    TestRuntimeRejectsIncompleteConfiguration();
    puts("Xbox 360 SDK-independent platform tests passed.");
    return 0;
}
