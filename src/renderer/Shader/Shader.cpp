#include "Shader.h"
#include <bit>
#include <stdexcept>
#include <string>
#include "../VulkanRenderer/VulkanConversions.h"
#include "../VulkanRenderer/ResourceLayout.h"

Shader::Shader(VulkanDevice* device, GraphicShaderSettings shaderSettings, const VertexLayout* vertexLayout,
               std::vector<const ResourceLayout*> layouts, std::vector<ShaderStage>& stages)
    : device(device), settings(std::move(shaderSettings)), resourceLayouts(std::move(layouts))
{
    base.stages = std::move(stages);
    for (const ResourceLayout* l : resourceLayouts) base.setLayouts.push_back(l->get());

    base.pushConstantsSize = settings.pushConstantsSize;
    if (base.pushConstantsSize % 4 != 0 || base.pushConstantsSize > 128)
        throw std::invalid_argument("Tamaño del push constant invalido: " + std::to_string(base.pushConstantsSize));

    state.topology      = toVk(settings.topology);
    state.polygonMode   = toVk(settings.polygonMode);
    state.cullMode      = toVk(settings.cullMode);
    state.frontFace     = toVk(settings.frontFace);
    state.lineWidth     = settings.lineWidth;
    state.depthTest     = settings.depthTest;
    state.depthWrite    = settings.depthWrite;
    state.sampleShading = settings.sampleShading;
    state.vertexLayout  = vertexLayout;
}

Shader::~Shader() = default;

GraphicsPipeline* Shader::getPipeline(VkRenderPass renderPass, const TargetSignature& target)
{
    if (pipelines.contains(target)) return pipelines[target].get();
    GraphicsState s = state;
    s.multisamplerSamples = std::countr_zero(static_cast<uint32_t>(target.samples));
    auto pipeline = std::make_unique<GraphicsPipeline>(device, renderPass, base, s);
    return pipelines.emplace(target, std::move(pipeline)).first->second.get();
}
