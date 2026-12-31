#ifndef PLATFORM_XBOX360_RUNTIME_HPP
#define PLATFORM_XBOX360_RUNTIME_HPP

// The XDK provides the Win32 runtime types and calls the shared engine expects:
// LARGE_INTEGER, SYSTEMTIME, FILETIME, OVERLAPPED, handles, errors, heap and time.
#include <xtl.h>

unsigned int GetLastFileErrorCodeForViewer();
void SetThreadName(unsigned int threadId, const char* name);

#endif
