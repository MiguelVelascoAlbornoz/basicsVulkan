// RenderTypes.h  (público, sin Vulkan)
#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include <filesystem>

#include "Handle.h"


class ResourceLayout;
using ResourceLayoutHandle = Handle<ResourceLayout>;
enum class PrimitiveTopology { PointList, LineList, LineStrip, TriangleList, TriangleStrip, TriangleFan };
enum class PolygonMode       { Fill, Line, Point };
enum class CullMode          { None, Front, Back, FrontAndBack };
enum class FrontFace         { Clockwise, CounterClockwise };
enum class ShaderType { Vertex, Fragment, Geometry, Compute };
struct ShaderMacro {
    std::string name;
    std::string value = "1";
};

struct ShaderStageDesc {
    ShaderType type;
    std::string src;                 // "postProcess"
    std::vector<ShaderMacro> macros = {};
    std::string entry = "main";
    std::filesystem::path includePath = "assets/shaders/";
};
struct UniformBufferSlot
{
    size_t count;
};
struct GraphicShaderSettings
{
    uint32_t pushConstantsSize = 0;
    PrimitiveTopology topology = PrimitiveTopology::TriangleList;
    PolygonMode polygonMode = PolygonMode::Fill;
    CullMode cullMode = CullMode::None;
    FrontFace frontFace = FrontFace::Clockwise;
    int multisamplerSamples = 0;
    float lineWidth = 1.0f;
    bool depthTest = true, depthWrite = true, sampleShading = false;
    int msaaPower = 0;
    std::vector<ResourceLayoutHandle> resourceLayouts;   // la posición es el número de set
};
