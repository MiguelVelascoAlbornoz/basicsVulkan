//
// Created by Miguel on 22/12/2026.
//

#ifndef BASICSVULKAN_SHADER_H
#define BASICSVULKAN_SHADER_H
// Shader.h

#pragma once

#include <unordered_map>
#include <vector>
#include "../common/GraphicShaderSettings.h"
#include "../common/DataType.h"
#include "vulkan/vulkan_core.h"
#include "../VulkanRenderer/GraphicsPipeline.h"
#include "../RenderTarget.h"
#include "../VertexLayout.h"
class VulkanDevice;
class ShaderStage;
class Shader {
public:
    Shader(VulkanDevice* device, VkDescriptorPool pool, GraphicShaderSettings settings,const VertexLayout* vertexLayout,
           std::vector<ShaderStage>& stagesDesc);
    void linkUniformBuffer(const UniformBuffer& uniformBuffer, uint32_t binding);
    ~Shader();
    GraphicsPipeline* getPipeline(VkRenderPass renderPass, const TargetSignature& target);
    Shader(const Shader&) = delete;
    Shader& operator=(const Shader&) = delete;

    bool canBeUsed(){ return uniformBufferSlotsUsed == settings.uniformSlots.size(); }
    const VertexLayout* getVertexLayout() const { return state.vertexLayout; }
    size_t getPushConstantSize() const { return settings.pushConstantsSize; }
private:
    PipelineConfigBase base;
    GraphicsState state;
    VkDescriptorPool pool;
    VulkanDevice* device;
    GraphicShaderSettings settings;
    std::vector<ShaderStageDesc> stagesDesc;
    std::vector<const UniformBuffer*> linkedUniformBuffers;
    size_t uniformBufferSlotsUsed = 0;
    struct TargetSignatureHash {
        size_t operator()(const TargetSignature& s) const {
            size_t h = std::hash<int>{}(s.color);
            h = h * 31 + std::hash<int>{}(s.depth);
            h = h * 31 + std::hash<int>{}(s.samples);
            return h;
        }
    };
    std::unordered_map<TargetSignature, std::unique_ptr<GraphicsPipeline>, TargetSignatureHash> pipelines;
};

#endif //BASICSVULKAN_SHADER_H
