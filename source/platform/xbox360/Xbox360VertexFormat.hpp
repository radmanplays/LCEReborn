#ifndef PLATFORM_XBOX360_XBOX360VERTEXFORMAT_HPP
#define PLATFORM_XBOX360_XBOX360VERTEXFORMAT_HPP

#include <stddef.h>
#include <stdint.h>

#include "game/client/render/C4JRender.hpp"

namespace xbox360
{
struct TerrainVertex
{
    int16_t x;
    int16_t y;
    int16_t z;
    uint16_t color;
    int16_t u;
    int16_t v;
    uint16_t light;
    int16_t baseOffset;
};

struct StandardVertex
{
    float x;
    float y;
    float z;
    float u;
    float v;
    uint32_t color;
    uint32_t normal;
    uint32_t light;
};

struct VertexLayout
{
    size_t stride;
    bool compact;
    bool hasLayerData;
};

enum class PrimitiveTopology : uint8_t
{
    TriangleList,
    TriangleStrip,
    TriangleFan,
    QuadList,
    LineList,
    LineStrip
};

inline bool ResolveVertexLayout(C4JRender::eVertexType type, VertexLayout& layout)
{
    switch (type)
    {
    case C4JRender::eVertexType_Default:
    case C4JRender::eVertexType_DefaultLighting:
    case C4JRender::eVertexType_TexGen:
    case C4JRender::eVertexType_Entity:
    case C4JRender::eVertexType_EntityLighting:
        layout = VertexLayout{sizeof(StandardVertex), false, false};
        return true;
    case C4JRender::eVertexType_Terrain:
        layout = VertexLayout{sizeof(TerrainVertex), true, true};
        return true;
    case C4JRender::eVertexType_UI:
    case C4JRender::eVertexType_ScalingGridUI:
    case C4JRender::eVertexType_TiledUI:
        layout = VertexLayout{8, false, false};
        return true;
    case C4JRender::eVertexType_ColouredUI:
        layout = VertexLayout{20, false, false};
        return true;
    default:
        return false;
    }
}

inline bool ResolvePrimitiveTopology(C4JRender::ePrimitiveType type, PrimitiveTopology& topology)
{
    switch (type)
    {
    case C4JRender::ePrimitiveType_Triangles:
        topology = PrimitiveTopology::TriangleList;
        return true;
    case C4JRender::ePrimitiveType_TriangleStrip:
        topology = PrimitiveTopology::TriangleStrip;
        return true;
    case C4JRender::ePrimitiveType_TriangleFan:
        topology = PrimitiveTopology::TriangleFan;
        return true;
    case C4JRender::ePrimitiveType_Quads:
        topology = PrimitiveTopology::QuadList;
        return true;
    case C4JRender::ePrimitiveType_Lines:
        topology = PrimitiveTopology::LineList;
        return true;
    case C4JRender::ePrimitiveType_LineStrip:
        topology = PrimitiveTopology::LineStrip;
        return true;
    default:
        return false;
    }
}

static_assert(sizeof(TerrainVertex) == 16, "Terrain vertex layout must match BufferBuilder");
static_assert(sizeof(StandardVertex) == 32, "Standard vertex layout must match BufferBuilder");
}

#endif
