// VulkanConversions.h  (solo lo incluyen los .cpp del renderer)
#pragma once

#include "PipelineBase.h"
#include "../common/GraphicShaderSettings.h"
#include "../common/DataType.h"
#include "../common/ResourceBinding.h"

inline VkPrimitiveTopology toVk(PrimitiveTopology t) {
    switch (t) {
    case PrimitiveTopology::PointList:     return VK_PRIMITIVE_TOPOLOGY_POINT_LIST;
    case PrimitiveTopology::LineList:      return VK_PRIMITIVE_TOPOLOGY_LINE_LIST;
    case PrimitiveTopology::LineStrip:     return VK_PRIMITIVE_TOPOLOGY_LINE_STRIP;
    case PrimitiveTopology::TriangleList:  return VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    case PrimitiveTopology::TriangleStrip: return VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP;
    case PrimitiveTopology::TriangleFan:   return VK_PRIMITIVE_TOPOLOGY_TRIANGLE_FAN;
    }
    return VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
}

inline VkPolygonMode toVk(PolygonMode m) {
    switch (m) {
    case PolygonMode::Fill:  return VK_POLYGON_MODE_FILL;
    case PolygonMode::Line:  return VK_POLYGON_MODE_LINE;
    case PolygonMode::Point: return VK_POLYGON_MODE_POINT;
    }
    return VK_POLYGON_MODE_FILL;
}

inline VkCullModeFlags toVk(CullMode c) {
    switch (c) {
    case CullMode::None:         return VK_CULL_MODE_NONE;
    case CullMode::Front:        return VK_CULL_MODE_FRONT_BIT;
    case CullMode::Back:         return VK_CULL_MODE_BACK_BIT;
    case CullMode::FrontAndBack: return VK_CULL_MODE_FRONT_AND_BACK;
    }
    return VK_CULL_MODE_NONE;
}

inline VkFrontFace toVk(FrontFace f) {
    switch (f) {
    case FrontFace::Clockwise:        return VK_FRONT_FACE_CLOCKWISE;
    case FrontFace::CounterClockwise: return VK_FRONT_FACE_COUNTER_CLOCKWISE;
    }
    return VK_FRONT_FACE_CLOCKWISE;
}

inline VkShaderStageFlagBits toVk(ShaderType s)
{
    switch (s)
    {
        case ShaderType::Vertex: return VK_SHADER_STAGE_VERTEX_BIT;
        case ShaderType::Fragment: return VK_SHADER_STAGE_FRAGMENT_BIT;
        case ShaderType::Compute: return VK_SHADER_STAGE_COMPUTE_BIT;
        case ShaderType::Geometry: return VK_SHADER_STAGE_GEOMETRY_BIT;
    default: return VK_SHADER_STAGE_VERTEX_BIT;
    }
}
constexpr VkFormat toVk(const DataType type)
{
    switch (type)
    {
    case DataType::Float32: return VK_FORMAT_R32_SFLOAT;

    case DataType::Int32:   return VK_FORMAT_R32_SINT;
    case DataType::UInt32:  return VK_FORMAT_R32_UINT;

    case DataType::Int16:   return VK_FORMAT_R16_SINT;
    case DataType::UInt16:  return VK_FORMAT_R16_UINT;

    case DataType::UInt64:  return VK_FORMAT_R64_UINT;

    case DataType::Int8:    return VK_FORMAT_R8_SINT;
    case DataType::UInt8:   return VK_FORMAT_R8_UINT;

    case DataType::Vec2:    return VK_FORMAT_R32G32_SFLOAT;
    case DataType::Vec3:    return VK_FORMAT_R32G32B32_SFLOAT;
    case DataType::Vec4:    return VK_FORMAT_R32G32B32A32_SFLOAT;

    case DataType::Mat4:
        // Una matriz ocupa 4 atributos vec4, no un único VkFormat.
        return VK_FORMAT_UNDEFINED;
    default:
        throw std::invalid_argument("Unknown DataType");
    }

    return VK_FORMAT_UNDEFINED;
}
inline std::string toGlslStage(const ShaderType s)
{
    switch (s)
    {
    case ShaderType::Vertex:   return "vert";
    case ShaderType::Fragment: return "frag";
    case ShaderType::Compute:  return "comp";
    case ShaderType::Geometry: return "geom";
    default: throw std::invalid_argument("Unknown shader type");
    }
}
#include "../common/RenderTargetSettings.h"
#include "OffScreenTarget.h"

inline VkFormat toVk(ColorFormat f) {
    switch (f) {
    case ColorFormat::RGBA8:      return VK_FORMAT_R8G8B8A8_UNORM;
    case ColorFormat::RGBA8_SRGB: return VK_FORMAT_R8G8B8A8_SRGB;
    case ColorFormat::RGBA16F:    return VK_FORMAT_R16G16B16A16_SFLOAT;
    }
    throw std::invalid_argument("Unknown ColorFormat");
}

inline VkSampleCountFlagBits toVk(MsaaSamples s) {
    switch (s) {
    case MsaaSamples::X1: return VK_SAMPLE_COUNT_1_BIT;
    case MsaaSamples::X2: return VK_SAMPLE_COUNT_2_BIT;
    case MsaaSamples::X4: return VK_SAMPLE_COUNT_4_BIT;
    case MsaaSamples::X8: return VK_SAMPLE_COUNT_8_BIT;
    }
    throw std::invalid_argument("Unknown MsaaSamples");
}

inline OffscreenDesc toVk(const RenderTargetSettings& s) {
    return {
        .extent = { s.width, s.height },
        .colorFormat = toVk(s.colorFormat),
        .samples = toVk(s.samples),
        .depth = s.depth,
        .sampledDepth = s.sampledDepth
    };
}
inline VkDescriptorType toVk(BindingType bindingType )
{
    switch (bindingType)
    {
    case BindingType::UniformBuffer : return VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    case BindingType::Texture : return VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    case BindingType::StorageImage: return VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;
        default: throw std::invalid_argument("Unknown BindingType");
    }
}
#include "../common/Image.h"   // donde definas ImageUse y has()

inline VkImageUsageFlags toVk(ImageUse use)
{
    VkImageUsageFlags flags = 0;
    if (has(use, ImageUse::Sampled)) flags |= VK_IMAGE_USAGE_SAMPLED_BIT;
    if (has(use, ImageUse::CopySrc)) flags |= VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
    if (has(use, ImageUse::CopyDst)) flags |= VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    if (has(use, ImageUse::Storage)) flags |= VK_IMAGE_USAGE_STORAGE_BIT;
    return flags;
}