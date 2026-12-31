#ifndef PLATFORM_XBOX360_C4JEVENTIMPL_HPP
#define PLATFORM_XBOX360_C4JEVENTIMPL_HPP

#include <xtl.h>

#include "platform/C4JEvent.hpp"

class C4JEventImpl : public C4JEvent
{
public:
    C4JEventImpl(C4JEvent::EMode mode = C4JEvent::Mode0);
    virtual ~C4JEventImpl();

    virtual void Set();
    virtual void Clear();
    virtual unsigned int WaitForSignal(int timeout);

private:
    bool m_autoReset;
    HANDLE m_event;
};

#endif
