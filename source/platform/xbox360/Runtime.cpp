#include "platform/xbox360/Runtime.hpp"

unsigned int GetLastFileErrorCodeForViewer()
{
    return static_cast<unsigned int>(GetLastError());
}

void SetThreadName(unsigned int, const char*)
{
}
