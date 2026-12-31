#include "game/core/CriticalSection.hpp"

void InitializeCriticalSection(C4JCriticalSection* criticalSection)
{
    ::InitializeCriticalSection(&criticalSection->section);
}

void InitializeCriticalSectionAndSpinCount(C4JCriticalSection* criticalSection, unsigned long spinCount)
{
    ::InitializeCriticalSectionAndSpinCount(&criticalSection->section, spinCount);
}

void EnterCriticalSection(C4JCriticalSection* criticalSection)
{
    ::EnterCriticalSection(&criticalSection->section);
}

int TryEnterCriticalSection(C4JCriticalSection* criticalSection)
{
    return ::TryEnterCriticalSection(&criticalSection->section);
}

void LeaveCriticalSection(C4JCriticalSection* criticalSection)
{
    ::LeaveCriticalSection(&criticalSection->section);
}

void DeleteCriticalSection(C4JCriticalSection* criticalSection)
{
    ::DeleteCriticalSection(&criticalSection->section);
}
