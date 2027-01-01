#ifndef PLATFORM_XBOX360_XBOX360GRAPHICS_HPP
#define PLATFORM_XBOX360_XBOX360GRAPHICS_HPP

#include "platform/xbox360/Xbox360Services.hpp"

struct D3DDevice;

namespace xbox360
{
class XboxGraphicsService : public GraphicsService
{
public:
    XboxGraphicsService();
    virtual ~XboxGraphicsService();

    virtual Result Initialize();
    virtual void Shutdown();
    virtual Result BeginFrame();
    virtual Result Present();
    Result Clear(unsigned int flags);
    D3DDevice* GetDevice() const { return m_device; }

    // Color is D3DCOLOR ARGB. The clear runs in BeginFrame.
    void SetClearColor(unsigned int color) { m_clearColor = color; }
    bool IsInitialized() const { return m_device != NULL; }

private:
    D3DDevice* m_device;
    unsigned int m_clearColor;
};
}

#endif
