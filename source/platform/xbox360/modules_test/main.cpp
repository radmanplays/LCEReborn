// Native Xbox 360 compile check for the platform modules. The job is to link
// every concrete module into a real XEX; this is not a game entry point.
#include "game/core/CriticalSection.hpp"
#include "platform/xbox360/C4JEventArrayImpl.hpp"
#include "platform/xbox360/C4JEventImpl.hpp"
#include "platform/xbox360/C4JThreadImpl.hpp"
#include "platform/xbox360/PlatformTiming.hpp"
#include "platform/xbox360/Runtime.hpp"
#include "platform/xbox360/TLSStorage.hpp"
#include "platform/xbox360/Xbox360FileSystem.hpp"
#include "platform/xbox360/Xbox360Graphics.hpp"
#include "platform/xbox360/Renderer.hpp"
#include "platform/xbox360/Xbox360Input.hpp"
#include "platform/xbox360/Xbox360VertexFormat.hpp"
#include "platform/xbox360/CInput.hpp"
#include "platform/xbox360/CProfile.hpp"
#include "platform/xbox360/CStorage.hpp"
#include "platform/xbox360/FileApi.hpp"

class C4JStorage;
C4JStorage* gStorage = NULL;

namespace
{
int ModuleDone(void*)
{
    return 3;
}
}

int main()
{
    xbox360::VertexLayout terrainLayout;
    if (!xbox360::ResolveVertexLayout(C4JRender::eVertexType_Terrain, terrainLayout)
        || terrainLayout.stride != sizeof(xbox360::TerrainVertex) || !terrainLayout.hasLayerData)
        return 1;

    xbox360::TerrainVertex packedTerrainVertex = {1024, 0, -1024, 0x7FFFu, 4096, 8192, 0xFFFFu, -32};
    xbox360::ExpandedTerrainVertex expandedTerrainVertex;
    if (!xbox360::DecodeTerrainVertices(&packedTerrainVertex, 1, &expandedTerrainVertex, 1)
        || expandedTerrainVertex.x != 1.0f || expandedTerrainVertex.z != -1.0f
        || expandedTerrainVertex.u != 0.5f || expandedTerrainVertex.v != 1.0f)
        return 1;

    uint16_t quadIndices[6] = {};
    size_t quadIndexCount = 0;
    if (!xbox360::BuildQuadTriangleIndices(4, quadIndices, 6, quadIndexCount)
        || quadIndexCount != 6 || quadIndices[0] != 0 || quadIndices[2] != 2
        || quadIndices[3] != 0 || quadIndices[5] != 3)
        return 1;
    xbox360::VertexLayout standardLayout;
    if (!xbox360::ResolveVertexLayout(C4JRender::eVertexType_Default, standardLayout)
        || standardLayout.stride != sizeof(xbox360::StandardVertex))
        return 1;

    C4JEventImpl automatic(C4JEvent::Mode0);
    automatic.Set();
    automatic.WaitForSignal(0);

    C4JEventArrayImpl events(2, C4JEventArray::Mode0);
    events.Set(0);
    events.WaitForAny(0);

    C4JThreadImpl thread(&ModuleDone, NULL, "module-test", 0);
    thread.Run();
    thread.WaitForCompletion(100);
    const int exitCode = thread.GetExitCode();

    C4JCriticalSection criticalSection;
    InitializeCriticalSection(&criticalSection);
    EnterCriticalSection(&criticalSection);
    LeaveCriticalSection(&criticalSection);
    DeleteCriticalSection(&criticalSection);

    xbox360::XboxInputService input;
    input.Initialize();
    xbox360::ControllerState state;
    input.PollState(0, state);
    input.Shutdown();

    if (gRenderer == NULL || gRendererInstance != gRenderer)
        return 1;
    gRenderer->MatrixMode(0);
    gRenderer->MatrixSetIdentity();
    gRenderer->MatrixTranslate(2.0f, 3.0f, 4.0f);
    float* model = gRenderer->MatrixGet(0);
    if (model == NULL || model[12] != 2.0f || model[13] != 3.0f || model[14] != 4.0f)
        return 1;
    gRenderer->MatrixPush();
    gRenderer->MatrixScale(2.0f, 2.0f, 2.0f);
    gRenderer->MatrixPop();
    if (gRenderer->GetUnsupportedDrawCallCount() != 0 || gRenderer->IsInitialised())
        return 1;

    xbox360::XboxGraphicsService graphics;
    graphics.SetClearColor(0xFF101418u);
    graphics.Shutdown();

    xbox360::XboxFileSystemService files;
    files.Initialize();
    files.Shutdown();

    const unsigned int attributes = LceXboxGetFileAttributesA("xbox360-module-test-missing");
    (void)attributes;

    CInput gameInput;
    gameInput.Initialise(4, 64, 32);
    gameInput.Tick();

    CProfile profile;
    CStorage storage;
    (void)profile;
    (void)storage;

    SetThreadName(0, "main");
    return exitCode == 3 && GetLastFileErrorCodeForViewer() != 0xFFFFFFFFu ? 0 : 1;
}
