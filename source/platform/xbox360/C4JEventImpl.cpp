#include "platform/xbox360/C4JEventImpl.hpp"

C4JEventImpl::C4JEventImpl(C4JEvent::EMode mode)
    : m_autoReset(mode != C4JEvent::Mode1), m_event(NULL)
{
    // Mode0 is auto-reset, Mode1 is manual-reset. This matches the PC and Wii U backends.
    m_event = CreateEvent(NULL, m_autoReset ? FALSE : TRUE, FALSE, NULL);
}

C4JEventImpl::~C4JEventImpl()
{
    if (m_event != NULL)
        CloseHandle(m_event);
}

void C4JEventImpl::Set()
{
    if (m_event != NULL)
        SetEvent(m_event);
}

void C4JEventImpl::Clear()
{
    if (m_event != NULL)
        ResetEvent(m_event);
}

unsigned int C4JEventImpl::WaitForSignal(int timeout)
{
    if (m_event == NULL)
        return WaitTimeout;

    const DWORD milliseconds = timeout < 0 ? INFINITE : static_cast<DWORD>(timeout);
    return WaitForSingleObject(m_event, milliseconds) == WAIT_OBJECT_0 ? WaitSignalled : WaitTimeout;
}
