//
// Created by Miguel on 22/12/2026.
//

#include "Shader.h"
#include "../VulkanRenderer/ShaderModule.h"
#include "../VulkanRenderer/VulkanConversions.h"
#include "../VulkanRenderer/GraphicsPipeline.h"
#include "../VulkanRenderer/VulkanDevice.h"
#include "../RenderTarget.h"
#include <memory>

#include "../VulkanRenderer/UniformBuffer.h"


Shader::Shader(VulkanDevice* device, VkDescriptorPool pool,GraphicShaderSettings settings,const VertexLayout* vertexLayout, std::vector<ShaderStageDesc> stagesDesc) : pool(pool), device(device),settings(std::move(settings))
{
    std::vector<ShaderStage> stages;
    for (const auto& [type, src, macros, entry] : stagesDesc) {
        ShaderStage stage;
        stage.stage  = toVk(type);
        std::vector<std::string> macrosValues;
        std::vector<std::string> macrosNames;
        for (auto [name, value] : macros)
        {
            macrosValues.push_back(value);
            macrosNames.push_back(name);
        }
        std::string stageName = toGlslStage(type);
        stage.module = std::make_shared<ShaderModule>(device->getDevice(), VulkanDevice::compileShader(src,macrosValues,macrosNames, this->settings.includesPath,stageName));
        stage.entry  = std::move(entry);
        stages.push_back(stage);
    }
    base.stages = std::move(stages);

    base.pushConstantsSize = this->settings.pushConstantsSize;
    if (base.pushConstantsSize % 4 != 0 || base.pushConstantsSize > 128) throw std::invalid_argument("Tamaño del push constant invalid: "+std::to_string(base.pushConstantsSize));
    state.topology      = toVk(this->settings.topology);
    state.polygonMode   = toVk(this->settings.polygonMode);
    state.cullMode      = toVk(this->settings.cullMode);
    state.frontFace     = toVk(this->settings.frontFace);
    state.lineWidth     = this->settings.lineWidth;
    state.depthTest     = this->settings.depthTest;
    state.depthWrite    = this->settings.depthWrite;
    state.sampleShading = this->settings.sampleShading;
    for (UniformBufferSlot slot : this->settings.uniformSlots)
    {
        linkedUniformBuffers.push_back(nullptr);
        base.uniformObjects.push_back({.count = slot.count});
    }
    state.vertexLayout = vertexLayout;
}

void Shader::linkUniformBuffer(const UniformBuffer& uniformBuffer, const uint32_t binding)
{
    if (binding >= base.uniformObjects.size()) throw std::invalid_argument("invalid uniform buffer binding (out of bounds): "+ std::to_string(binding));
    if (linkedUniformBuffers[binding] != nullptr) throw std::invalid_argument("slot requested to link is already linked (call unlink before): "+ std::to_string(binding));
    linkedUniformBuffers[binding] = &uniformBuffer;
    for (auto it = pipelines.begin(); it != pipelines.end(); ++it)
    {
        it->second->setUniform(uniformBuffer,binding);
    }
    uniformBufferSlotsUsed++;
}

Shader::~Shader() = default;

GraphicsPipeline* Shader::getPipeline(VkRenderPass renderPass, const TargetSignature& target)
{
    if (!canBeUsed()) throw std::invalid_argument("Los uniforms del shader no estan definidos.\nNecesarios: "+std::to_string(base.uniformObjects.size())+"\nDefinidos: "+std::to_string(uniformBufferSlotsUsed));
    if (pipelines.contains(target)) return pipelines[target].get();
    GraphicsState s = state;
    s.multisamplerSamples = std::countr_zero(static_cast<uint32_t>(target.samples));

    auto pipeline = std::make_unique<GraphicsPipeline>(device, pool, renderPass, base, s);
    for (size_t i = 0; i < linkedUniformBuffers.size(); ++i)
    {
        if (linkedUniformBuffers[i] != nullptr) pipeline->setUniform(*linkedUniformBuffers[i],i);
    }
    return pipelines.emplace(target, std::move(pipeline)).first->second.get();
}