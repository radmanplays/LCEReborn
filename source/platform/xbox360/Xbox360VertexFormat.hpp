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

struct ExpandedTerrainVertex
{
    float x;
    float y;
    float z;
    float u;
    float v;
    uint16_t packedColor;
    uint16_t packedLight;
    int16_t baseXOffset;
    uint16_t padding;
};

inline bool DecodeTerrainVertices(const TerrainVertex* source, size_t vertexCount,
                                  ExpandedTerrainVertex* destination, size_t destinationCapacity)
{
    if ((source == nullptr && vertexCount != 0)
        || (destination == nullptr && vertexCount != 0)
        || destinationCapacity < vertexCount)
        return false;

    for (size_t index = 0; index < vertexCount; ++index)
    {
        destination[index].x = static_cast<float>(source[index].x) / 1024.0f;
        destination[index].y = static_cast<float>(source[index].y) / 1024.0f;
        destination[index].z = static_cast<float>(source[index].z) / 1024.0f;
        destination[index].u = static_cast<float>(source[index].u) / 8192.0f;
        destination[index].v = static_cast<float>(source[index].v) / 8192.0f;
        destination[index].packedColor = source[index].color;
        destination[index].packedLight = source[index].light;
        destination[index].baseXOffset = source[index].baseOffset;
        destination[index].padding = 0;
    }
    return true;
}

inline bool BuildQuadTriangleIndices(size_t vertexCount, uint16_t* indices,
                                     size_t indexCapacity, size_t& indexCount)
{
    indexCount = 0;
    if (vertexCount == 0)
        return true;
    if ((vertexCount & 3) != 0 || vertexCount > 65536 || indices == nullptr)
        return false;

    const size_t required = (vertexCount / 4) * 6;
    if (indexCapacity < required)
        return false;

    for (size_t quad = 0; quad < vertexCount / 4; ++quad)
    {
        const uint16_t first = static_cast<uint16_t>(quad * 4);
        const size_t offset = quad * 6;
        indices[offset + 0] = first;
        indices[offset + 1] = static_cast<uint16_t>(first + 1);
        indices[offset + 2] = static_cast<uint16_t>(first + 2);
        indices[offset + 3] = first;
        indices[offset + 4] = static_cast<uint16_t>(first + 2);
        indices[offset + 5] = static_cast<uint16_t>(first + 3);
    }
    indexCount = required;
    return true;
}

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
static_assert(sizeof(ExpandedTerrainVertex) == 28, "Expanded terrain vertex stride changed");
static_assert(sizeof(StandardVertex) == 32, "Standard vertex layout must match BufferBuilder");
}

#endif
