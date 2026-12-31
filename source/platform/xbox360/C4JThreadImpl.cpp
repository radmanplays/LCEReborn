#include "platform/xbox360/C4JThreadImpl.hpp"

#include <stdio.h>

namespace
{
volatile DWORD s_mainThreadId = 0;
DWORD s_currentThreadSlot = TLS_OUT_OF_INDEXES;
C4JThreadImpl s_mainThread("Main thread");

DWORD CurrentThreadSlot()
{
    if (s_currentThreadSlot == TLS_OUT_OF_INDEXES)
        s_currentThreadSlot = TlsAlloc();
    return s_currentThreadSlot;
}
}

void C4JThread::Sleep(int milliseconds)
{
    C4JThreadImpl::Sleep(milliseconds);
}

uint32_t C4JThread::getCurrentThread()
{
    return C4JThreadImpl::getCurrentThread();
}

bool C4JThread::isMainThread()
{
    return C4JThreadImpl::isMainThread();
}

const char* C4JThread::getCurrentThreadName()
{
    return C4JThreadImpl::getCurrentThreadName();
}

void C4JThreadImpl::Sleep(int milliseconds)
{
    ::Sleep(static_cast<DWORD>(milliseconds < 0 ? 0 : milliseconds));
}

uint32_t C4JThreadImpl::getCurrentThread()
{
    return static_cast<uint32_t>(GetCurrentThreadId());
}

bool C4JThreadImpl::isMainThread()
{
    if (s_mainThreadId == 0)
        s_mainThreadId = GetCurrentThreadId();
    return GetCurrentThreadId() == s_mainThreadId;
}

const char* C4JThreadImpl::getCurrentThreadName()
{
    const DWORD slot = s_currentThreadSlot;
    if (slot != TLS_OUT_OF_INDEXES)
    {
        C4JThreadImpl* current = static_cast<C4JThreadImpl*>(TlsGetValue(slot));
        if (current != NULL)
            return current->getName();
    }
    return isMainThread() ? s_mainThread.getName() : "";
}

void C4JThreadImpl::SetMainThreadID()
{
    s_mainThreadId = GetCurrentThreadId();
}

DWORD WINAPI C4JThreadImpl::ThreadEntry(LPVOID argument)
{
    C4JThreadImpl* thread = static_cast<C4JThreadImpl*>(argument);
    const DWORD slot = CurrentThreadSlot();
    if (slot != TLS_OUT_OF_INDEXES)
        TlsSetValue(slot, thread);

    const int result = thread->m_entry(thread->m_argument);
    thread->m_exitCode = static_cast<uint32_t>(result);

    if (thread->m_deleteOnExit)
    {
        delete thread;
        return static_cast<DWORD>(result);
    }

    thread->m_running = false;
    if (thread->m_completionEvent != NULL)
        thread->m_completionEvent->Set();
    return static_cast<DWORD>(result);
}

C4JThreadImpl::C4JThreadImpl(int (*entry)(void*), void* argument, const char* name, int stackSize)
    : m_argument(argument), m_entry(entry), m_stackSize(stackSize), m_handle(NULL), m_processor(-1),
      m_running(false), m_started(false), m_exitCode(STILL_ACTIVE), m_deleteOnExit(false),
      m_completionEvent(new C4JEventImpl(C4JEvent::Mode1))
{
    snprintf(m_name, sizeof(m_name), "(4J) %s", name);
}

C4JThreadImpl::C4JThreadImpl(const char* name)
    : m_argument(NULL), m_entry(NULL), m_stackSize(0), m_handle(NULL), m_processor(0),
      m_running(true), m_started(true), m_exitCode(STILL_ACTIVE), m_deleteOnExit(false),
      m_completionEvent(NULL)
{
    snprintf(m_name, sizeof(m_name), "(4J) %s", name);
    if (s_mainThreadId == 0)
        s_mainThreadId = GetCurrentThreadId();
}

C4JThreadImpl::~C4JThreadImpl()
{
    if (m_handle != NULL)
    {
        if (m_started && !m_deleteOnExit)
            WaitForCompletion(-1);
        CloseHandle(m_handle);
        m_handle = NULL;
    }
    delete m_completionEvent;
    m_completionEvent = NULL;
}

void C4JThreadImpl::Run()
{
    bool expected = false;
    if (!m_started.compare_exchange_strong(expected, true))
        return;

    m_running = true;
    DWORD threadId = 0;
    m_handle = CreateThread(NULL, static_cast<DWORD>(m_stackSize), &C4JThreadImpl::ThreadEntry, this, 0, &threadId);
    if (m_handle == NULL)
    {
        m_running = false;
        m_exitCode = static_cast<uint32_t>(-1);
        if (m_deleteOnExit)
            delete this;
        else if (m_completionEvent != NULL)
            m_completionEvent->Set();
        return;
    }

    if (m_processor >= 0 && m_processor <= 5)
        XSetThreadProcessor(m_handle, m_processor);
}

bool C4JThreadImpl::isRunning()
{
    return m_running;
}

bool C4JThreadImpl::hasStarted()
{
    return m_started;
}

void C4JThreadImpl::SetProcessor(int processor)
{
    m_processor = processor;
    if (m_handle != NULL && processor >= 0 && processor <= 5)
        XSetThreadProcessor(m_handle, processor);
}

uint32_t C4JThreadImpl::GetProcessor()
{
    return static_cast<uint32_t>(m_processor);
}

void C4JThreadImpl::SetPriority(int priority)
{
    // shortcut: thread priorities are not applied yet; the PC backend is a no-op too.
    (void)priority;
}

uint32_t C4JThreadImpl::WaitForCompletion(int milliseconds)
{
    if (m_started && m_completionEvent != NULL)
        return m_completionEvent->WaitForSignal(milliseconds);
    return 0;
}

int C4JThreadImpl::GetExitCode()
{
    return static_cast<int>(m_exitCode);
}

const char* C4JThreadImpl::getName()
{
    return m_name;
}

void C4JThreadImpl::SetDeleteOnExit(bool deleteOnExit)
{
    m_deleteOnExit = deleteOnExit;
}
