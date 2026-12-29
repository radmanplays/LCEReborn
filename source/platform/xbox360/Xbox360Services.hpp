#ifndef PLATFORM_XBOX360_XBOX360SERVICES_HPP
#define PLATFORM_XBOX360_XBOX360SERVICES_HPP

#include <stddef.h>
#include <stdint.h>

#include "platform/xbox360/Xbox360Platform.hpp"

namespace xbox360
{
struct IPv4Endpoint
{
    uint32_t address; // IPv4 address in host byte order.
    uint16_t port;
};

enum class MemoryPool
{
    Default,
    Graphics,
    Audio
};

class GraphicsService : public Subsystem
{
public:
    virtual Result BeginFrame() = 0;
    virtual Result Present() = 0;
};

class AudioService : public Subsystem
{
public:
    virtual Result SetMasterVolume(float volume) = 0;
    // Interleaved stereo frames; the service consumes/copies the samples before returning.
    virtual Result SubmitStereoPcm(const int16_t* samples, size_t frameCount, unsigned int sampleRate) = 0;
};

class InputService : public Subsystem
{
public:
    virtual Result PollController(unsigned int slot, RawControllerState& state, bool& connected) = 0;
};

class FileSystemService : public Subsystem
{
public:
    // On NoSpace, bytesRead reports the required file size; otherwise it reports bytes copied.
    virtual Result ReadFile(const char* path, void* destination, size_t capacity, size_t& bytesRead) = 0;
    // Success means the replacement is complete; failure must preserve the previous file.
    virtual Result WriteFileAtomic(const char* path, const void* data, size_t size) = 0;
    virtual Result RemoveFile(const char* path) = 0;
    virtual Result CreateDirectories(const char* path) = 0;
};

class StorageService : public Subsystem
{
public:
    virtual Result EnumerateDevices(uint32_t* deviceIds, size_t capacity, size_t& deviceCount) = 0;
    virtual Result ReadSave(unsigned int user, uint32_t deviceId, const char* saveName, void* destination,
                            size_t capacity, size_t& bytesRead) = 0;
    // Success means the replacement is complete; failure must preserve the previous save.
    virtual Result WriteSaveAtomic(unsigned int user, uint32_t deviceId, const char* saveName,
                                   const void* data, size_t size) = 0;
    virtual Result DeleteSave(unsigned int user, uint32_t deviceId, const char* saveName) = 0;
};

class MemoryService : public Subsystem
{
public:
    // Alignment must be a nonzero power of two; nullptr indicates allocation failure.
    virtual void* Allocate(size_t size, size_t alignment, MemoryPool pool) = 0;
    virtual void Free(void* allocation, MemoryPool pool) = 0;
};

class ThreadingService : public Subsystem
{
public:
    typedef void (*ThreadEntry)(void*);
    typedef uintptr_t ThreadHandle;

    virtual Result CreateThread(ThreadEntry entry, void* context, size_t stackBytes, int priority,
                                ThreadHandle& handle) = 0;
    virtual Result JoinThread(ThreadHandle handle, unsigned int timeoutMilliseconds) = 0;
    virtual void Sleep(unsigned int milliseconds) = 0;
};

class TcpSocket
{
public:
    virtual ~TcpSocket() {}
    virtual Result Connect(const IPv4Endpoint& endpoint, unsigned int timeoutMilliseconds) = 0;
    virtual Result Listen(const IPv4Endpoint& endpoint, bool loopbackOnly) = 0;
    virtual Result Accept(unsigned int timeoutMilliseconds, TcpSocket*& accepted,
                          IPv4Endpoint& peer) = 0;
    virtual Result Send(const void* data, size_t size, size_t& bytesSent) = 0;
    virtual Result Receive(void* data, size_t capacity, unsigned int timeoutMilliseconds,
                           size_t& bytesReceived) = 0;
    virtual void Shutdown() = 0;
    virtual void Close() = 0;
};

class UdpSocket
{
public:
    virtual ~UdpSocket() {}
    virtual Result Open(uint16_t port, bool allowBroadcast) = 0;
    virtual Result SendTo(const IPv4Endpoint& endpoint, const void* data, size_t size,
                          size_t& bytesSent) = 0;
    virtual Result ReceiveFrom(void* data, size_t capacity, unsigned int timeoutMilliseconds,
                               size_t& bytesReceived, IPv4Endpoint& peer) = 0;
    virtual void Close() = 0;
};

class NetworkingService : public Subsystem
{
public:
    virtual Result ResolveIPv4(const char* host, IPv4Endpoint& endpoint) = 0;
    virtual Result CreateTcpSocket(TcpSocket*& socket) = 0;
    virtual void DestroyTcpSocket(TcpSocket* socket) = 0;
    virtual Result CreateUdpSocket(UdpSocket*& socket) = 0;
    virtual void DestroyUdpSocket(UdpSocket* socket) = 0;

    // The implementation must verify the HTTPS certificate chain and hostname.
    // It must not downgrade redirects or forward credentials across hostnames.
    virtual Result PerformHttps(const char* method, const char* url, const char* requestHeaders,
                                const void* requestBody, size_t requestSize, void* responseBody,
                                size_t responseCapacity, size_t& responseSize, unsigned int& statusCode,
                                unsigned int timeoutMilliseconds) = 0;
};

class ClockService : public Subsystem
{
public:
    virtual uint64_t NowMicroseconds() const = 0;
};
}

#endif
