#include "platform/xbox360/Renderer.hpp"
#include "platform/xbox360/Xbox360VertexFormat.hpp"

#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

Renderer* gRendererInstance = nullptr;

namespace
{
void* AllocateXboxAligned(size_t size, size_t alignment)
{
    if (alignment < sizeof(void*))
        alignment = sizeof(void*);
    if ((alignment & (alignment - 1)) != 0)
        return nullptr;
    if (size > static_cast<size_t>(-1) - alignment - sizeof(void*))
        return nullptr;
    void* allocation = malloc(size + alignment - 1 + sizeof(void*));
    if (allocation == nullptr)
        return nullptr;
    uintptr_t start = reinterpret_cast<uintptr_t>(allocation) + sizeof(void*);
    uintptr_t aligned = (start + alignment - 1) & ~(static_cast<uintptr_t>(alignment) - 1);
    reinterpret_cast<void**>(aligned)[-1] = allocation;
    return reinterpret_cast<void*>(aligned);
}

void FreeXboxAligned(void* memory)
{
    if (memory != nullptr)
        free(reinterpret_cast<void**>(memory)[-1]);
}
}

Renderer::Renderer()
    : mMatrixMode(0),
      mInitialised(false),
      mScreenGrabRequested(false),
      mFrameCount(0),
      mDrawCalls(0),
      mUnsupportedDrawCalls(0),
      mGamma(0xFFFFu),
      mCurrentViewport(eViewportType_FullScreen),
      mReservedMEM1(nullptr)
{
    memset(mMatrixStacks, 0, sizeof(mMatrixStacks));
    memset(mMatrixStackDepth, 0, sizeof(mMatrixStackDepth));
    memset(mMatrixDirty, 1, sizeof(mMatrixDirty));
    memset(mClearColour, 0, sizeof(mClearColour));
    memset(mScissor, 0, sizeof(mScissor));
    for (int mode = 0; mode < 4; ++mode)
    {
        SetIdentity(mMatrixStacks[mode][0]);
        mMatrixStackDepth[mode] = 1;
    }
    mGraphics.SetClearColor(0xFF101418u);
    gRendererInstance = this;
}

Renderer::~Renderer()
{
    mGraphics.Shutdown();
    if (gRendererInstance == this)
        gRendererInstance = nullptr;
    if (gRenderer == this)
        gRenderer = nullptr;
}

void Renderer::SetIdentity(float* matrix)
{
    memset(matrix, 0, sizeof(float) * 16);
    matrix[0] = matrix[5] = matrix[10] = matrix[15] = 1.0f;
}

void Renderer::MultiplyMatrix(const float* left, const float* right, float* result)
{
    float temporary[16];
    for (int column = 0; column < 4; ++column)
    {
        for (int row = 0; row < 4; ++row)
        {
            temporary[column * 4 + row] = 0.0f;
            for (int index = 0; index < 4; ++index)
                temporary[column * 4 + row] += left[index * 4 + row] * right[column * 4 + index];
        }
    }
    memcpy(result, temporary, sizeof(temporary));
}

float* Renderer::CurrentMatrix()
{
    return mMatrixStacks[mMatrixMode][mMatrixStackDepth[mMatrixMode] - 1];
}

void* Renderer::AllocateAligned(unsigned int size, unsigned int alignment)
{
    return AllocateXboxAligned(size, alignment);
}

void Renderer::FreeAligned(void* memory)
{
    FreeXboxAligned(memory);
}

void Renderer::Tick()
{
    return;
}

void Renderer::UpdateGamma(unsigned short gamma)
{
    mGamma = gamma;
}

void Renderer::MatrixMode(int mode)
{
    if (mode >= 0 && mode < 4)
        mMatrixMode = mode;
}

void Renderer::MatrixSetIdentity()
{
    SetIdentity(CurrentMatrix());
    mMatrixDirty[mMatrixMode] = true;
}

void Renderer::MatrixTranslate(float x, float y, float z)
{
    float matrix[16];
    SetIdentity(matrix);
    matrix[12] = x;
    matrix[13] = y;
    matrix[14] = z;
    MultiplyMatrix(CurrentMatrix(), matrix, CurrentMatrix());
    mMatrixDirty[mMatrixMode] = true;
}

void Renderer::MatrixRotate(float angle, float x, float y, float z)
{
    const float length = sqrtf(x * x + y * y + z * z);
    if (length <= 0.000001f)
        return;
    x /= length;
    y /= length;
    z /= length;
    const float cosine = cosf(angle);
    const float sine = sinf(angle);
    const float oneMinusCosine = 1.0f - cosine;
    float matrix[16];
    SetIdentity(matrix);
    matrix[0] = cosine + x * x * oneMinusCosine;
    matrix[1] = x * y * oneMinusCosine + z * sine;
    matrix[2] = x * z * oneMinusCosine - y * sine;
    matrix[4] = x * y * oneMinusCosine - z * sine;
    matrix[5] = cosine + y * y * oneMinusCosine;
    matrix[6] = y * z * oneMinusCosine + x * sine;
    matrix[8] = x * z * oneMinusCosine + y * sine;
    matrix[9] = y * z * oneMinusCosine - x * sine;
    matrix[10] = cosine + z * z * oneMinusCosine;
    MultiplyMatrix(CurrentMatrix(), matrix, CurrentMatrix());
    mMatrixDirty[mMatrixMode] = true;
}

void Renderer::MatrixScale(float x, float y, float z)
{
    float matrix[16];
    SetIdentity(matrix);
    matrix[0] = x;
    matrix[5] = y;
    matrix[10] = z;
    MultiplyMatrix(CurrentMatrix(), matrix, CurrentMatrix());
    mMatrixDirty[mMatrixMode] = true;
}

void Renderer::MatrixPerspective(float fieldOfView, float aspect, float nearDistance, float farDistance)
{
    if (aspect <= 0.0f || nearDistance <= 0.0f || farDistance <= nearDistance)
        return;
    const float halfAngle = fieldOfView * 0.008726646259971648f;
    const float cotangent = 1.0f / tanf(halfAngle);
    float matrix[16] = {};
    matrix[0] = cotangent / aspect;
    matrix[5] = cotangent;
    matrix[10] = -(farDistance + nearDistance) / (farDistance - nearDistance);
    matrix[11] = -1.0f;
    matrix[14] = -(2.0f * farDistance * nearDistance) / (farDistance - nearDistance);
    MultiplyMatrix(CurrentMatrix(), matrix, CurrentMatrix());
    mMatrixDirty[mMatrixMode] = true;
}

void Renderer::MatrixOrthogonal(float left, float right, float bottom, float top, float nearDistance, float farDistance)
{
    if (right == left || top == bottom || farDistance == nearDistance)
        return;
    float matrix[16] = {};
    matrix[0] = 2.0f / (right - left);
    matrix[5] = 2.0f / (top - bottom);
    matrix[10] = -2.0f / (farDistance - nearDistance);
    matrix[12] = -(right + left) / (right - left);
    matrix[13] = -(top + bottom) / (top - bottom);
    matrix[14] = -(farDistance + nearDistance) / (farDistance - nearDistance);
    matrix[15] = 1.0f;
    MultiplyMatrix(CurrentMatrix(), matrix, CurrentMatrix());
    mMatrixDirty[mMatrixMode] = true;
}

void Renderer::MatrixPop()
{
    if (mMatrixStackDepth[mMatrixMode] > 1)
        --mMatrixStackDepth[mMatrixMode];
    mMatrixDirty[mMatrixMode] = true;
}

void Renderer::MatrixPush()
{
    if (mMatrixStackDepth[mMatrixMode] >= 32)
        return;
    float* source = CurrentMatrix();
    float* destination = mMatrixStacks[mMatrixMode][mMatrixStackDepth[mMatrixMode]++];
    memcpy(destination, source, sizeof(float) * 16);
    mMatrixDirty[mMatrixMode] = true;
}

void Renderer::MatrixMult(float* matrix)
{
    if (matrix == nullptr)
        return;
    MultiplyMatrix(CurrentMatrix(), matrix, CurrentMatrix());
    mMatrixDirty[mMatrixMode] = true;
}

float* Renderer::MatrixGet(int mode)
{
    if (mode < 0 || mode >= 4)
        return nullptr;
    return mMatrixStacks[mode][mMatrixStackDepth[mode] - 1];
}

void Renderer::Set_matrixDirty()
{
    for (int mode = 0; mode < 4; ++mode)
    {
        SetIdentity(mMatrixStacks[mode][0]);
        mMatrixStackDepth[mode] = 1;
        mMatrixDirty[mode] = true;
    }
}

void Renderer::Initialise()
{
    if (mInitialised)
        return;
    mInitialised = mGraphics.Initialize().Succeeded();
}

void Renderer::InitialiseContext()
{
    mMatrixDirty[0] = mMatrixDirty[1] = mMatrixDirty[2] = mMatrixDirty[3] = true;
}

void Renderer::StartFrame()
{
    if (mInitialised)
        mGraphics.BeginFrame();
}

void Renderer::TEMP_PatchStateFromIggy()
{
    return;
}

void Renderer::ResetRenderState()
{
    return;
}

void Renderer::StartDRCFrame(bool bCopyFrame)
{
    (void)bCopyFrame;
    return;
}

void Renderer::DoScreenGrabOnNextPresent()
{
    mScreenGrabRequested = true;
}

void Renderer::Present()
{
    if (mInitialised)
        mGraphics.Present();
    ++mFrameCount;
}

void Renderer::Clear(int flags)
{
    if (!mInitialised)
        return;
    unsigned int d3dFlags = 0;
    if ((flags & 2) != 0)
        d3dFlags |= 1u;
    if ((flags & 1) != 0)
        d3dFlags |= 2u;
    mGraphics.Clear(d3dFlags);
}

void Renderer::SetClearColour(const float* colour)
{
    if (colour == nullptr)
        return;
    for (int channel = 0; channel < 4; ++channel)
    {
        float value = colour[channel];
        if (value < 0.0f) value = 0.0f;
        if (value > 1.0f) value = 1.0f;
        mClearColour[channel] = value;
    }
    const unsigned int red = static_cast<unsigned int>(mClearColour[0] * 255.0f + 0.5f);
    const unsigned int green = static_cast<unsigned int>(mClearColour[1] * 255.0f + 0.5f);
    const unsigned int blue = static_cast<unsigned int>(mClearColour[2] * 255.0f + 0.5f);
    const unsigned int alpha = static_cast<unsigned int>(mClearColour[3] * 255.0f + 0.5f);
    mGraphics.SetClearColor((alpha << 24) | (red << 16) | (green << 8) | blue);
}

bool Renderer::IsWidescreen()
{
    return false;
}

bool Renderer::IsHiDef()
{
    return false;
}

void Renderer::CaptureThumbnail(ImageFileBuffer* buffer)
{
    (void)buffer;
    return;
}

void Renderer::CaptureScreen(ImageFileBuffer* buffer, _XSOCIAL_PREVIEWIMAGE* previewImage)
{
    (void)buffer;
    (void)previewImage;
    return;
}

void Renderer::BeginConditionalSurvey(int survey)
{
    (void)survey;
    return;
}

void Renderer::EndConditionalSurvey()
{
    return;
}

void Renderer::BeginConditionalRendering(int survey)
{
    (void)survey;
    return;
}

void Renderer::EndConditionalRendering()
{
    return;
}

void Renderer::BeginOrderIndependentAlpha()
{
    return;
}

void Renderer::EndOrderIndependentAlpha()
{
    return;
}

void Renderer::ReleaseForeground()
{
    return;
}

void Renderer::AcquiredForeground()
{
    return;
}

void Renderer::WiiUWaitDrawDone()
{
    return;
}

int Renderer::GetFramesSinceBoot()
{
    return static_cast<int>(mFrameCount);
}

void Renderer::DrawVertices(ePrimitiveType primitiveType, int numVertices, void* vertices, eVertexType vertexType, ePixelShaderType pixelShaderType, unsigned char* layers)
{
    (void)primitiveType;
    (void)pixelShaderType;
    (void)layers;
    if (numVertices <= 0 || vertices == nullptr)
        return;
    xbox360::VertexLayout layout;
    if (!xbox360::ResolveVertexLayout(vertexType, layout) || layout.stride == 0)
    {
        ++mUnsupportedDrawCalls;
        return;
    }
    if (layout.compact && (numVertices & 3) != 0)
    {
        ++mUnsupportedDrawCalls;
        return;
    }
    ++mDrawCalls;
    ++mUnsupportedDrawCalls;
}

void Renderer::CBuffLockStaticCreations()
{
    return;
}

int Renderer::CBuffCreate(int count)
{
    (void)count;
    return -1;
}

void Renderer::CBuffDelete(int firstId, int count)
{
    (void)firstId;
    (void)count;
    return;
}

void Renderer::CBuffStart(int id, bool bApplyLighting)
{
    (void)id;
    (void)bApplyLighting;
    return;
}

void Renderer::CBuffClear(int id)
{
    (void)id;
    return;
}

int Renderer::CBuffSize(int id)
{
    (void)id;
    return 0;
}

void Renderer::CBuffEnd()
{
    return;
}

bool Renderer::CBuffCall(int id, bool bApplyMatrix, unsigned char layerMask)
{
    (void)id;
    (void)bApplyMatrix;
    (void)layerMask;
    return false;
}

void Renderer::CBuffTick()
{
    return;
}

void Renderer::CBuffDeferredModeStart()
{
    return;
}

void Renderer::CBuffDeferredModeEnd()
{
    return;
}

int Renderer::GetMaxTextures()
{
    return 0;
}

int Renderer::TextureCreate()
{
    return -1;
}

void Renderer::TextureFree(int texture)
{
    (void)texture;
    return;
}

void Renderer::TextureBind(int texture)
{
    (void)texture;
    return;
}

void Renderer::TextureBind(int stage, int texture)
{
    (void)stage;
    (void)texture;
    return;
}

void Renderer::TextureBindMask(int stage)
{
    (void)stage;
    return;
}

void Renderer::TextureBindVertex(int texture)
{
    (void)texture;
    return;
}

void Renderer::TextureSetTextureLevels(int levels)
{
    (void)levels;
    return;
}

int Renderer::TextureGetTextureLevels()
{
    return 0;
}

void Renderer::TextureData(int width, int height, void* data, int level, eTextureFormat format)
{
    (void)width;
    (void)height;
    (void)data;
    (void)level;
    (void)format;
    return;
}

void Renderer::TextureDataUpdate(int x, int y, int width, int height, void* data, int level)
{
    (void)x;
    (void)y;
    (void)width;
    (void)height;
    (void)data;
    (void)level;
    return;
}

void Renderer::TextureSetParam(int parameter, int value)
{
    (void)parameter;
    (void)value;
    return;
}

void Renderer::TextureDynamicUpdateStart()
{
    return;
}

void Renderer::TextureDynamicUpdateEnd()
{
    return;
}

int Renderer::LoadTextureData(const char* fileName, D3DXIMAGE_INFO* info, int** data)
{
    (void)fileName;
    (void)info;
    (void)data;
    return -1;
}

int Renderer::LoadTextureData(unsigned char* fileData, unsigned int fileSize, D3DXIMAGE_INFO* info, int** data)
{
    (void)fileData;
    (void)fileSize;
    (void)info;
    (void)data;
    return -1;
}

int Renderer::SaveTextureData(const char* fileName, D3DXIMAGE_INFO* info, int* data)
{
    (void)fileName;
    (void)info;
    (void)data;
    return -1;
}

int Renderer::SaveTextureDataToMemory(void* destination, int destinationSize, int* bytesWritten, int width, int height, int* data)
{
    (void)destination;
    (void)destinationSize;
    (void)bytesWritten;
    (void)width;
    (void)height;
    (void)data;
    return -1;
}

void Renderer::TextureGetStats()
{
    return;
}

void Renderer::StateSetColour(float red, float green, float blue, float alpha)
{
    (void)red;
    (void)green;
    (void)blue;
    (void)alpha;
    return;
}

void Renderer::StateSetColourAdd(float red, float green, float blue, float alpha)
{
    (void)red;
    (void)green;
    (void)blue;
    (void)alpha;
    return;
}

void Renderer::StateSetTexColour(int stage, float red, float green, float blue, float alpha)
{
    (void)stage;
    (void)red;
    (void)green;
    (void)blue;
    (void)alpha;
    return;
}

void Renderer::StateSetDepthMask(bool bDepthMask)
{
    (void)bDepthMask;
    return;
}

void Renderer::StateSetBlendEnable(bool bBlend)
{
    (void)bBlend;
    return;
}

void Renderer::StateSetBlendFunc(int source, int destination)
{
    (void)source;
    (void)destination;
    return;
}

void Renderer::StateSetBlendFactor(unsigned int factor)
{
    (void)factor;
    return;
}

void Renderer::StateSetAlphaFunc(int alphaFunc, float reference)
{
    (void)alphaFunc;
    (void)reference;
    return;
}

void Renderer::StateSetDepthFunc(int depthFunc)
{
    (void)depthFunc;
    return;
}

void Renderer::StateSetFaceCull(bool bFaceCull)
{
    (void)bFaceCull;
    return;
}

void Renderer::StateSetFaceCullCW(bool bClockwise)
{
    (void)bClockwise;
    return;
}

void Renderer::StateSetLineWidth(float width)
{
    (void)width;
    return;
}

void Renderer::StateSetWriteEnable(bool bRed, bool bGreen, bool bBlue, bool bAlpha)
{
    (void)bRed;
    (void)bGreen;
    (void)bBlue;
    (void)bAlpha;
    return;
}

void Renderer::StateSetDepthTestEnable(bool bDepthTest)
{
    (void)bDepthTest;
    return;
}

void Renderer::StateSetAlphaTestEnable(bool bAlphaTest)
{
    (void)bAlphaTest;
    return;
}

void Renderer::StateSetDepthSlopeAndBias(float slope, float bias)
{
    (void)slope;
    (void)bias;
    return;
}

void Renderer::StateSetFogEnable(bool bFog)
{
    (void)bFog;
    return;
}

void Renderer::StateSetFogMode(int mode)
{
    (void)mode;
    return;
}

void Renderer::StateSetFogNearDistance(float nearDistance)
{
    (void)nearDistance;
    return;
}

void Renderer::StateSetFogFarDistance(float farDistance)
{
    (void)farDistance;
    return;
}

void Renderer::StateSetFogDensity(float density)
{
    (void)density;
    return;
}

void Renderer::StateSetFogColour(float red, float green, float blue)
{
    (void)red;
    (void)green;
    (void)blue;
    return;
}

void Renderer::StateSetLightingEnable(bool bLighting)
{
    (void)bLighting;
    return;
}

void Renderer::StateSetVertexTextureUV(float u, float v)
{
    (void)u;
    (void)v;
    return;
}

void Renderer::StateSetTextureScaleUI(float scaleU, float scaleV, float offsetU, float offsetV)
{
    (void)scaleU;
    (void)scaleV;
    (void)offsetU;
    (void)offsetV;
    return;
}

void Renderer::StateSetScalingGridUI(float left, float right, float top, float bottom, float innerLeft, float innerRight, float innerTop, float innerBottom, float scaleU, float scaleV)
{
    (void)left;
    (void)right;
    (void)top;
    (void)bottom;
    (void)innerLeft;
    (void)innerRight;
    (void)innerTop;
    (void)innerBottom;
    (void)scaleU;
    (void)scaleV;
    return;
}

void Renderer::StateSetLightColour(int light, float red, float green, float blue)
{
    (void)light;
    (void)red;
    (void)green;
    (void)blue;
    return;
}

void Renderer::StateSetLightAmbientColour(float red, float green, float blue)
{
    (void)red;
    (void)green;
    (void)blue;
    return;
}

void Renderer::StateSetLightDirection(int light, float x, float y, float z)
{
    (void)light;
    (void)x;
    (void)y;
    (void)z;
    return;
}

void Renderer::StateSetLightEnable(int light, bool bEnable)
{
    (void)light;
    (void)bEnable;
    return;
}

void Renderer::StateSetViewport(eViewportType viewport)
{
    mCurrentViewport = viewport;
}

void Renderer::StateGetScissorRect(unsigned int& left, unsigned int& top, unsigned int& right, unsigned int& bottom)
{
    left = mScissor[0];
    top = mScissor[1];
    right = mScissor[2];
    bottom = mScissor[3];
}

void Renderer::StateSetScissorRect(unsigned int left, unsigned int top, unsigned int right, unsigned int bottom)
{
    mScissor[0] = left;
    mScissor[1] = top;
    mScissor[2] = right;
    mScissor[3] = bottom;
}

void Renderer::StateSetEnableViewportClipPlanes(bool bEnable)
{
    (void)bEnable;
    return;
}

void Renderer::StateSetTexGenCol(int coordinate, float x, float y, float z, float w, bool bEyeLinear)
{
    (void)coordinate;
    (void)x;
    (void)y;
    (void)z;
    (void)w;
    (void)bEyeLinear;
    return;
}

void Renderer::StateSetStencil(int stencilFunc, unsigned char reference, unsigned char compareMask, unsigned char writeMask)
{
    (void)stencilFunc;
    (void)reference;
    (void)compareMask;
    (void)writeMask;
    return;
}

void Renderer::StateSetForceLOD(int lod)
{
    (void)lod;
    return;
}

void Renderer::StateSetLerpColour(float red, float green, float blue, float alpha)
{
    (void)red;
    (void)green;
    (void)blue;
    (void)alpha;
    return;
}

void Renderer::SetLayeredColour(int layer, float red, float green, float blue)
{
    (void)layer;
    (void)red;
    (void)green;
    (void)blue;
    return;
}

void Renderer::SetLayeredParam(int layer, int slot, float offset, float scale)
{
    (void)layer;
    (void)slot;
    (void)offset;
    (void)scale;
    return;
}

void Renderer::SetLayeredTextureSize(int width, int height)
{
    (void)width;
    (void)height;
    return;
}

void Renderer::StateSetBoneMatrixData(int bone)
{
    (void)bone;
    return;
}

void Renderer::StateSetBoneMatrixNull(int bone)
{
    (void)bone;
    return;
}

void Renderer::StateSetVertexAlphaDistance(float distance)
{
    (void)distance;
    return;
}

void Renderer::StateSetVertexAlpha(float alpha)
{
    (void)alpha;
    return;
}

int Renderer::GetNumCommandBufferVertsDrawnLastFrame()
{
    return 0;
}

int Renderer::GetNumVertsInCommandBuffer(int id)
{
    (void)id;
    return 0;
}

void Renderer::BeginEvent(const wchar_t* name)
{
    (void)name;
    return;
}

void Renderer::EndEvent()
{
    return;
}

void* Renderer::MemoryAllocMEM1(unsigned int size, unsigned int alignment, bool bReserved)
{
    if (bReserved)
    {
        if (mReservedMEM1 == nullptr)
            mReservedMEM1 = AllocateAligned(size, alignment);
        return mReservedMEM1;
    }
    return AllocateAligned(size, alignment);
}

void Renderer::MemoryFreeMEM1(void* memory)
{
    if (memory == nullptr)
        return;
    if (memory == mReservedMEM1)
        mReservedMEM1 = nullptr;
    FreeAligned(memory);
}

void* Renderer::MemoryAllocMEM2(unsigned int size, unsigned int alignment)
{
    return AllocateAligned(size, alignment);
}

void Renderer::MemoryFreeMEM2(void* memory)
{
    FreeAligned(memory);
}

void* Renderer::MemoryAllocBucket(unsigned int size, unsigned int alignment)
{
    return AllocateAligned(size, alignment);
}

void Renderer::MemoryFreeBucket(void* memory)
{
    FreeAligned(memory);
}


Renderer* gRenderer = new Renderer();
