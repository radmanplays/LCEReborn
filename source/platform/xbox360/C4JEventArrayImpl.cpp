#include "platform/xbox360/C4JEventArrayImpl.hpp"

namespace
{
const unsigned int kWaitSignalled = 0;
const unsigned int kWaitTimeout = 0x102;
}

C4JEventArrayImpl::C4JEventArrayImpl(int count, C4JEventArray::EMode mode)
    : m_count(count > 0 ? count : 0), m_mode(mode), m_events(NULL)
{
    if (m_count == 0)
        return;

    m_events = new HANDLE[m_count];
    // Mode0 is auto-reset, Mode1 is manual-reset. This matches the PC and Wii U backends.
    const BOOL manualReset = (m_mode == C4JEventArray::Mode1) ? TRUE : FALSE;
    for (int index = 0; index < m_count; ++index)
        m_events[index] = CreateEvent(NULL, manualReset, FALSE, NULL);
}

C4JEventArrayImpl::~C4JEventArrayImpl()
{
    if (m_events != NULL)
    {
        for (int index = 0; index < m_count; ++index)
        {
            if (m_events[index] != NULL)
                CloseHandle(m_events[index]);
        }
        delete[] m_events;
    }
}

bool C4JEventArrayImpl::HasEvents() const
{
    if (m_count == 0 || m_events == NULL)
        return false;
    for (int index = 0; index < m_count; ++index)
    {
        if (m_events[index] == NULL)
            return false;
    }
    return true;
}

DWORD C4JEventArrayImpl::WaitMilliseconds(int timeout) const
{
    return timeout < 0 ? INFINITE : static_cast<DWORD>(timeout);
}

void C4JEventArrayImpl::Set(int index)
{
    if (m_events != NULL && index >= 0 && index < m_count && m_events[index] != NULL)
        SetEvent(m_events[index]);
}

void C4JEventArrayImpl::Clear(int index)
{
    if (m_events != NULL && index >= 0 && index < m_count && m_events[index] != NULL)
        ResetEvent(m_events[index]);
}

void C4JEventArrayImpl::SetAll()
{
    for (int index = 0; index < m_count; ++index)
        Set(index);
}

void C4JEventArrayImpl::ClearAll()
{
    for (int index = 0; index < m_count; ++index)
        Clear(index);
}

unsigned int C4JEventArrayImpl::WaitForAll(int timeout)
{
    if (m_count == 0)
        return kWaitSignalled;
    if (!HasEvents())
        return kWaitTimeout;

    // Auto-reset events clear when the wait completes, matching the PC backend.
    return WaitForMultipleObjects(static_cast<DWORD>(m_count), m_events, TRUE, WaitMilliseconds(timeout)) == WAIT_OBJECT_0
        ? kWaitSignalled
        : kWaitTimeout;
}

unsigned int C4JEventArrayImpl::WaitForAny(int timeout)
{
    if (m_count == 0)
        return kWaitTimeout;
    if (!HasEvents())
        return kWaitTimeout;

    const DWORD result = WaitForMultipleObjects(static_cast<DWORD>(m_count), m_events, FALSE, WaitMilliseconds(timeout));
    return result < WAIT_OBJECT_0 + static_cast<DWORD>(m_count) ? kWaitSignalled : kWaitTimeout;
}

unsigned int C4JEventArrayImpl::WaitForSingle(int index, int timeout)
{
    if (m_events == NULL || index < 0 || index >= m_count || m_events[index] == NULL)
        return kWaitTimeout;

    return WaitForSingleObject(m_events[index], WaitMilliseconds(timeout)) == WAIT_OBJECT_0
        ? kWaitSignalled
        : kWaitTimeout;
}

void C4JEventArrayImpl::Cancel()
{
    // No waiters are interrupted on Xbox. The PC backend does the same.
}
