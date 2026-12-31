#include "game/core/CriticalSection.hpp"

void InitializeCriticalSection(C4JCriticalSection* criticalSection)
{
    RtlInitializeCriticalSection(&criticalSection->section);
}

void InitializeCriticalSectionAndSpinCount(C4JCriticalSection* criticalSection, unsigned long spinCount)
{
    RtlInitializeCriticalSectionAndSpinCount(&criticalSection->section, spinCount);
}

void EnterCriticalSection(C4JCriticalSection* criticalSection)
{
    RtlEnterCriticalSection(&criticalSection->section);
}

int TryEnterCriticalSection(C4JCriticalSection* criticalSection)
{
    return RtlTryEnterCriticalSection(&criticalSection->section);
}

void LeaveCriticalSection(C4JCriticalSection* criticalSection)
{
    RtlLeaveCriticalSection(&criticalSection->section);
}

void DeleteCriticalSection(C4JCriticalSection* criticalSection)
{
    RtlDeleteCriticalSection(&criticalSection->section);
}
