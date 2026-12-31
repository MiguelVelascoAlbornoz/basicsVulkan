// Público, sin Vulkan: describe la forma de un ResourceSet.
#pragma once
#include <cstdint>
#include "Handle.h"

enum class ShaderType;
class ResourceLayout;
class ResourceSet;

using ResourceSetHandle    = Handle<ResourceSet>;

enum class BindingType { UniformBuffer,Texture,StorageImage };
enum class TargetImage { Color, Depth };

struct ResourceBinding {
    uint32_t binding;
    BindingType type = BindingType::UniformBuffer;
    std::vector<ShaderType> stages;
};
