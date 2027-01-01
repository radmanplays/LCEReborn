#ifndef LCE_XBOX360_TESTS_FAKE_D3D9_H
#define LCE_XBOX360_TESTS_FAKE_D3D9_H

// Host test stand-in for the XDK's <d3d9.h> clear/present surface.
#include <xtl.h>
#include <stddef.h>

typedef LONG HRESULT;
typedef unsigned int UINT;
typedef DWORD D3DCOLOR;

typedef struct D3DDevice
{
    int unused;
} D3DDevice;

typedef struct D3DRECT
{
    int x1;
    int y1;
    int x2;
    int y2;
} D3DRECT;

typedef struct D3DPRESENT_PARAMETERS
{
    UINT BackBufferWidth;
    UINT BackBufferHeight;
    DWORD BackBufferFormat;
    UINT BackBufferCount;
    DWORD MultiSampleType;
    DWORD MultiSampleQuality;
    DWORD SwapEffect;
    void* hDeviceWindow;
    BOOL Windowed;
    BOOL EnableAutoDepthStencil;
    DWORD AutoDepthStencilFormat;
    DWORD Flags;
    UINT FullScreen_RefreshRateInHz;
    UINT PresentationInterval;
} D3DPRESENT_PARAMETERS;

enum
{
    D3DDEVTYPE_HAL = 1,
    D3DCREATE_HARDWARE_VERTEXPROCESSING = 0x40,
    D3DFMT_A8R8G8B8 = 6,
    D3DFMT_D24S8 = 75,
    D3DMULTISAMPLE_NONE = 0,
    D3DSWAPEFFECT_DISCARD = 1,
    D3DCLEAR_TARGET = 1,
    D3DCLEAR_ZBUFFER = 2,
    D3DPRESENT_INTERVAL_ONE = 1
};

namespace fake_d3d9
{
inline int& CreateCount()
{
    static int count = 0;
    return count;
}

inline int& ClearCount()
{
    static int count = 0;
    return count;
}

inline int& PresentCount()
{
    static int count = 0;
    return count;
}

inline int& ReleaseCount()
{
    static int count = 0;
    return count;
}

inline HRESULT& CreateResult()
{
    static HRESULT result = 0;
    return result;
}

inline DWORD& LastClearColor()
{
    static DWORD color = 0;
    return color;
}

inline DWORD& LastClearFlags()
{
    static DWORD flags = 0;
    return flags;
}

inline void Reset()
{
    CreateCount() = 0;
    ClearCount() = 0;
    PresentCount() = 0;
    ReleaseCount() = 0;
    CreateResult() = 0;
    LastClearColor() = 0;
    LastClearFlags() = 0;
}
}

inline HRESULT Direct3D_CreateDevice(UINT, DWORD, void*, DWORD, D3DPRESENT_PARAMETERS*, D3DDevice** ppDevice)
{
    fake_d3d9::CreateCount()++;
    if (fake_d3d9::CreateResult() < 0)
    {
        *ppDevice = NULL;
        return fake_d3d9::CreateResult();
    }
    static D3DDevice device = {0};
    *ppDevice = &device;
    return 0;
}

inline void D3DDevice_Clear(D3DDevice*, DWORD, const D3DRECT*, DWORD flags, D3DCOLOR color, float, DWORD, BOOL)
{
    fake_d3d9::ClearCount()++;
    fake_d3d9::LastClearFlags() = flags;
    fake_d3d9::LastClearColor() = color;
}

inline void D3DDevice_Present(D3DDevice*)
{
    fake_d3d9::PresentCount()++;
}

inline void D3DDevice_Release(D3DDevice*)
{
    fake_d3d9::ReleaseCount()++;
}

#endif
