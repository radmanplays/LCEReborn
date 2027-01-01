#ifndef PLATFORM_XBOX360_RENDERER_HPP
#define PLATFORM_XBOX360_RENDERER_HPP

#include "game/client/render/C4JRender.hpp"
#include "platform/xbox360/Xbox360Graphics.hpp"

class Renderer : public C4JRender
{
public:
    Renderer();
    virtual ~Renderer();

    void Tick() override;
    void UpdateGamma(unsigned short gamma) override;
    void MatrixMode(int mode) override;
    void MatrixSetIdentity() override;
    void MatrixTranslate(float x, float y, float z) override;
    void MatrixRotate(float angle, float x, float y, float z) override;
    void MatrixScale(float x, float y, float z) override;
    void MatrixPerspective(float fieldOfView, float aspect, float nearDistance, float farDistance) override;
    void MatrixOrthogonal(float left, float right, float bottom, float top, float nearDistance, float farDistance) override;
    void MatrixPop() override;
    void MatrixPush() override;
    void MatrixMult(float* matrix) override;
    float* MatrixGet(int mode) override;
    void Set_matrixDirty() override;
    void Initialise() override;
    void InitialiseContext() override;
    void StartFrame() override;
    void TEMP_PatchStateFromIggy() override;
    void ResetRenderState() override;
    void StartDRCFrame(bool bCopyFrame) override;
    void DoScreenGrabOnNextPresent() override;
    void Present() override;
    void Clear(int flags) override;
    void SetClearColour(const float* colour) override;
    bool IsWidescreen() override;
    bool IsHiDef() override;
    void CaptureThumbnail(ImageFileBuffer* buffer) override;
    void CaptureScreen(ImageFileBuffer* buffer, _XSOCIAL_PREVIEWIMAGE* previewImage) override;
    void BeginConditionalSurvey(int survey) override;
    void EndConditionalSurvey() override;
    void BeginConditionalRendering(int survey) override;
    void EndConditionalRendering() override;
    void BeginOrderIndependentAlpha() override;
    void EndOrderIndependentAlpha() override;
    void ReleaseForeground() override;
    void AcquiredForeground() override;
    void WiiUWaitDrawDone() override;
    int GetFramesSinceBoot() override;
    void DrawVertices(ePrimitiveType primitiveType, int numVertices, void* vertices, eVertexType vertexType, ePixelShaderType pixelShaderType, unsigned char* layers) override;
    void CBuffLockStaticCreations() override;
    int CBuffCreate(int count) override;
    void CBuffDelete(int firstId, int count) override;
    void CBuffStart(int id, bool bApplyLighting) override;
    void CBuffClear(int id) override;
    int CBuffSize(int id) override;
    void CBuffEnd() override;
    bool CBuffCall(int id, bool bApplyMatrix, unsigned char layerMask) override;
    void CBuffTick() override;
    void CBuffDeferredModeStart() override;
    void CBuffDeferredModeEnd() override;
    int GetMaxTextures() override;
    int TextureCreate() override;
    void TextureFree(int texture) override;
    void TextureBind(int texture) override;
    void TextureBind(int stage, int texture) override;
    void TextureBindMask(int stage) override;
    void TextureBindVertex(int texture) override;
    void TextureSetTextureLevels(int levels) override;
    int TextureGetTextureLevels() override;
    void TextureData(int width, int height, void* data, int level, eTextureFormat format) override;
    void TextureDataUpdate(int x, int y, int width, int height, void* data, int level) override;
    void TextureSetParam(int parameter, int value) override;
    void TextureDynamicUpdateStart() override;
    void TextureDynamicUpdateEnd() override;
    int LoadTextureData(const char* fileName, D3DXIMAGE_INFO* info, int** data) override;
    int LoadTextureData(unsigned char* fileData, unsigned int fileSize, D3DXIMAGE_INFO* info, int** data) override;
    int SaveTextureData(const char* fileName, D3DXIMAGE_INFO* info, int* data) override;
    int SaveTextureDataToMemory(void* destination, int destinationSize, int* bytesWritten, int width, int height, int* data) override;
    void TextureGetStats() override;
    void StateSetColour(float red, float green, float blue, float alpha) override;
    void StateSetColourAdd(float red, float green, float blue, float alpha) override;
    void StateSetTexColour(int stage, float red, float green, float blue, float alpha) override;
    void StateSetDepthMask(bool bDepthMask) override;
    void StateSetBlendEnable(bool bBlend) override;
    void StateSetBlendFunc(int source, int destination) override;
    void StateSetBlendFactor(unsigned int factor) override;
    void StateSetAlphaFunc(int alphaFunc, float reference) override;
    void StateSetDepthFunc(int depthFunc) override;
    void StateSetFaceCull(bool bFaceCull) override;
    void StateSetFaceCullCW(bool bClockwise) override;
    void StateSetLineWidth(float width) override;
    void StateSetWriteEnable(bool bRed, bool bGreen, bool bBlue, bool bAlpha) override;
    void StateSetDepthTestEnable(bool bDepthTest) override;
    void StateSetAlphaTestEnable(bool bAlphaTest) override;
    void StateSetDepthSlopeAndBias(float slope, float bias) override;
    void StateSetFogEnable(bool bFog) override;
    void StateSetFogMode(int mode) override;
    void StateSetFogNearDistance(float nearDistance) override;
    void StateSetFogFarDistance(float farDistance) override;
    void StateSetFogDensity(float density) override;
    void StateSetFogColour(float red, float green, float blue) override;
    void StateSetLightingEnable(bool bLighting) override;
    void StateSetVertexTextureUV(float u, float v) override;
    void StateSetTextureScaleUI(float scaleU, float scaleV, float offsetU, float offsetV) override;
    void StateSetScalingGridUI(float left, float right, float top, float bottom, float innerLeft, float innerRight, float innerTop, float innerBottom, float scaleU, float scaleV) override;
    void StateSetLightColour(int light, float red, float green, float blue) override;
    void StateSetLightAmbientColour(float red, float green, float blue) override;
    void StateSetLightDirection(int light, float x, float y, float z) override;
    void StateSetLightEnable(int light, bool bEnable) override;
    void StateSetViewport(eViewportType viewport) override;
    void StateGetScissorRect(unsigned int& left, unsigned int& top, unsigned int& right, unsigned int& bottom) override;
    void StateSetScissorRect(unsigned int left, unsigned int top, unsigned int right, unsigned int bottom) override;
    void StateSetEnableViewportClipPlanes(bool bEnable) override;
    void StateSetTexGenCol(int coordinate, float x, float y, float z, float w, bool bEyeLinear) override;
    void StateSetStencil(int stencilFunc, unsigned char reference, unsigned char compareMask, unsigned char writeMask) override;
    void StateSetForceLOD(int lod) override;
    void StateSetLerpColour(float red, float green, float blue, float alpha) override;
    void SetLayeredColour(int layer, float red, float green, float blue) override;
    void SetLayeredParam(int layer, int slot, float offset, float scale) override;
    void SetLayeredTextureSize(int width, int height) override;
    void StateSetBoneMatrixData(int bone) override;
    void StateSetBoneMatrixNull(int bone) override;
    void StateSetVertexAlphaDistance(float distance) override;
    void StateSetVertexAlpha(float alpha) override;
    int GetNumCommandBufferVertsDrawnLastFrame() override;
    int GetNumVertsInCommandBuffer(int id) override;
    void BeginEvent(const wchar_t* name) override;
    void EndEvent() override;
    void* MemoryAllocMEM1(unsigned int size, unsigned int alignment, bool bReserved) override;
    void MemoryFreeMEM1(void* memory) override;
    void* MemoryAllocMEM2(unsigned int size, unsigned int alignment) override;
    void MemoryFreeMEM2(void* memory) override;
    void* MemoryAllocBucket(unsigned int size, unsigned int alignment) override;
    void MemoryFreeBucket(void* memory) override;

    unsigned int GetUnsupportedDrawCallCount() const { return mUnsupportedDrawCalls; }
    bool IsInitialised() const { return mInitialised; }

private:
    void* AllocateAligned(unsigned int size, unsigned int alignment);
    static void FreeAligned(void* memory);
    float* CurrentMatrix();
    static void SetIdentity(float* matrix);
    static void MultiplyMatrix(const float* left, const float* right, float* result);

    xbox360::XboxGraphicsService mGraphics;
    float mMatrixStacks[4][32][16];
    int mMatrixStackDepth[4];
    int mMatrixMode;
    bool mMatrixDirty[4];
    bool mInitialised;
    bool mScreenGrabRequested;
    unsigned int mFrameCount;
    unsigned int mDrawCalls;
    unsigned int mUnsupportedDrawCalls;
    unsigned short mGamma;
    float mClearColour[4];
    unsigned int mScissor[4];
    eViewportType mCurrentViewport;
    void* mReservedMEM1;
};

extern Renderer* gRenderer;
extern Renderer* gRendererInstance;

#endif
