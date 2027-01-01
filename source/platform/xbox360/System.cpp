#include "game/core/System.hpp"
#include "platform/xbox360/PlatformTiming.hpp"

#include <cstring>
#include <stdint.h>

namespace
{
uint64_t CounterToUnits(uint64_t unitsPerSecond)
{
    LARGE_INTEGER counter;
    LARGE_INTEGER frequency;
    if (!QueryPerformanceCounter(&counter) || !QueryPerformanceFrequency(&frequency) || frequency.QuadPart <= 0)
        return 0;
    const uint64_t ticks = static_cast<uint64_t>(counter.QuadPart);
    const uint64_t rate = static_cast<uint64_t>(frequency.QuadPart);
    return (ticks / rate) * unitsPerSecond + (ticks % rate) * unitsPerSecond / rate;
}

bool IsLeapYear(int year)
{
    return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
}

uint64_t SystemTimeMillisecondsSince2000()
{
    SYSTEMTIME time;
    GetSystemTime(&time);
    int64_t days = 0;
    for (int year = 2000; year < static_cast<int>(time.wYear); ++year)
        days += IsLeapYear(year) ? 366 : 365;
    for (int year = static_cast<int>(time.wYear); year < 2000; ++year)
        days -= IsLeapYear(year) ? 366 : 365;

    static const unsigned short monthDays[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    for (unsigned int month = 1; month < time.wMonth; ++month)
    {
        days += monthDays[month - 1];
        if (month == 2 && IsLeapYear(time.wYear))
            ++days;
    }
    days += static_cast<int>(time.wDay) - 1;
    if (days < 0 || time.wMonth < 1 || time.wMonth > 12 || time.wDay < 1 || time.wDay > 31)
        return 0;
    const uint64_t milliseconds = static_cast<uint64_t>(days) * 86400000ULL;
    return milliseconds + static_cast<uint64_t>(time.wHour) * 3600000ULL
           + static_cast<uint64_t>(time.wMinute) * 60000ULL
           + static_cast<uint64_t>(time.wSecond) * 1000ULL + time.wMilliseconds;
}

template <typename T>
void ReverseBytes(T* value)
{
    unsigned char original[sizeof(T)];
    std::memcpy(original, value, sizeof(T));
    unsigned char* destination = reinterpret_cast<unsigned char*>(value);
    for (size_t index = 0; index < sizeof(T); ++index)
        destination[index] = original[sizeof(T) - index - 1];
}
}

void System::arraycopy(arrayWithLength<unsigned char> src, unsigned int srcPos, arrayWithLength<unsigned char>* dest,
                       unsigned int destPos, unsigned int length)
{
    std::memcpy(dest->data + destPos, src.data + srcPos, length);
}

void System::arraycopy(arrayWithLength<Node*> src, unsigned int srcPos, arrayWithLength<Node*>* dest,
                       unsigned int destPos, unsigned int length)
{
    System::arraycopy<Node*>(src, srcPos, dest, destPos, length);
}

void System::arraycopy(arrayWithLength<Biome*> src, unsigned int srcPos, arrayWithLength<Biome*>* dest,
                       unsigned int destPos, unsigned int length)
{
    System::arraycopy<Biome*>(src, srcPos, dest, destPos, length);
}

void System::arraycopy(arrayWithLength<int> src, unsigned int srcPos, arrayWithLength<int>* dest, unsigned int destPos,
                       unsigned int length)
{
    std::memcpy(dest->data + destPos, src.data + srcPos, length * sizeof(int));
}

void System::arraycopy(arrayWithLength<unsigned short> src, unsigned int srcPos, arrayWithLength<unsigned short>* dest,
                       unsigned int destPos, unsigned int length)
{
    std::memcpy(dest->data + destPos, src.data + srcPos, length * sizeof(unsigned short));
}

uint64_t System::processTime(ETimeGranularity granularity)
{
    switch (granularity)
    {
    case eTimeGranularity_MilliSecs:
        return CounterToUnits(1000ULL);
    case eTimeGranularity_MicroSecs:
        return CounterToUnits(1000000ULL);
    case eTimeGranularity_NanoSecs:
        return CounterToUnits(1000000000ULL);
    }
    return 0;
}

uint64_t System::processTimeInSeconds()
{
    return processTime(eTimeGranularity_MilliSecs) / 1000ULL;
}

long long System::processTimeInMilliSecs()
{
    return static_cast<long long>(processTime(eTimeGranularity_MilliSecs));
}

unsigned int System::processTimeInMicroSecs()
{
    return static_cast<unsigned int>(processTime(eTimeGranularity_MicroSecs));
}

uint64_t System::processTimeInNanoSecs()
{
    return processTime(eTimeGranularity_NanoSecs);
}

uint64_t System::currentRealTimeMillis()
{
    return SystemTimeMillisecondsSince2000();
}

uint64_t System::currentUnixEpochTimeSeconds()
{
    return currentRealTimeMillis() / 1000ULL;
}

void System::ReverseUSHORT(unsigned short* value)
{
    ReverseBytes(value);
}

void System::ReverseSHORT(short* value)
{
    ReverseBytes(value);
}

void System::ReverseULONG(unsigned int* value)
{
    ReverseBytes(value);
}

void System::ReverseULONG(unsigned long* value)
{
    ReverseBytes(value);
}

void System::ReverseINT(int* value)
{
    ReverseBytes(value);
}

void System::ReverseULONGLONG(long long* value)
{
    ReverseBytes(value);
}

void System::ReverseCHAR16A(char16_t* text, int count)
{
    for (int index = 0; index < count; ++index)
        ReverseBytes(&text[index]);
}
