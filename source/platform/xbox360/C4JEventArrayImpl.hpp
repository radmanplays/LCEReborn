#ifndef PLATFORM_XBOX360_C4JEVENTARRAYIMPL_HPP
#define PLATFORM_XBOX360_C4JEVENTARRAYIMPL_HPP

#include <xtl.h>

#include "platform/C4JEventArray.hpp"

class C4JEventArrayImpl : public C4JEventArray
{
public:
    C4JEventArrayImpl(int count, C4JEventArray::EMode mode);
    virtual ~C4JEventArrayImpl();

    virtual void Set(int index);
    virtual void Clear(int index);
    virtual void SetAll();
    virtual void ClearAll();
    virtual unsigned int WaitForAll(int timeout);
    virtual unsigned int WaitForAny(int timeout);
    virtual unsigned int WaitForSingle(int index, int timeout);
    virtual void Cancel();

private:
    bool HasEvents() const;
    DWORD WaitMilliseconds(int timeout) const;

    int m_count;
    C4JEventArray::EMode m_mode;
    HANDLE* m_events;
};

#endif
