#include "platform/xbox360/Xbox360Graphics.hpp"

#include <string.h>
#include <xtl.h>
#include <d3d9.h>

namespace xbox360
{
XboxGraphicsService::XboxGraphicsService() : m_device(NULL), m_clearColor(0xFF101418u)
{
}

XboxGraphicsService::~XboxGraphicsService()
{
    Shutdown();
}

Result XboxGraphicsService::Initialize()
{
    if (m_device != NULL)
        return Result(Status::AlreadyInitialized);

    // These are the ATG default display settings used by OXDK's d3dclear sample.
    D3DPRESENT_PARAMETERS present;
    memset(&present, 0, sizeof(present));
    present.BackBufferWidth = 640;
    present.BackBufferHeight = 480;
    present.BackBufferFormat = D3DFMT_A8R8G8B8;
    present.BackBufferCount = 1;
    present.MultiSampleType = D3DMULTISAMPLE_NONE;
    present.MultiSampleQuality = 0;
    present.SwapEffect = D3DSWAPEFFECT_DISCARD;
    present.hDeviceWindow = NULL;
    present.Windowed = FALSE;
    present.EnableAutoDepthStencil = TRUE;
    present.AutoDepthStencilFormat = D3DFMT_D24S8;
    present.Flags = 0;
    present.FullScreen_RefreshRateInHz = 0;
    present.PresentationInterval = D3DPRESENT_INTERVAL_ONE;

    D3DDevice* device = NULL;
    const HRESULT result = Direct3D_CreateDevice(0, D3DDEVTYPE_HAL, NULL, D3DCREATE_HARDWARE_VERTEXPROCESSING, &present,
                                                 &device);
    if (result < 0 || device == NULL)
        return Result(Status::IoError, static_cast<int>(result));

    m_device = device;
    return Result();
}

void XboxGraphicsService::Shutdown()
{
    if (m_device == NULL)
        return;
    D3DDevice_Release(m_device);
    m_device = NULL;
}

Result XboxGraphicsService::BeginFrame()
{
    if (m_device == NULL)
        return Result(Status::NotInitialized);
    return Clear(D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER);
}

Result XboxGraphicsService::Clear(unsigned int flags)
{
    if (m_device == NULL)
        return Result(Status::NotInitialized);
    D3DDevice_Clear(m_device, 0, NULL, flags, static_cast<D3DCOLOR>(m_clearColor), 1.0f, 0, FALSE);
    return Result();
}

Result XboxGraphicsService::Present()
{
    if (m_device == NULL)
        return Result(Status::NotInitialized);
    D3DDevice_Present(m_device);
    return Result();
}
}
