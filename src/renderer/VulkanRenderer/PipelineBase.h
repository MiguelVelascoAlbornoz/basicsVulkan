//
// Created by Miguel on 21/12/2026.
//

#ifndef BASICSVULKAN_PIPELINEBASE_H
#define BASICSVULKAN_PIPELINEBASE_H

#include <memory>
#include <string>
#include <vector>

#include "vulkan/vulkan_core.h"
#include "DescriptorBlock.h"
class ShaderModule;
class VulkanDevice;


// Parte común de la config
struct ShaderStage {
    VkShaderStageFlagBits stage;
    std::shared_ptr<ShaderModule> module;   // RAII
    std::vector<std::string> shaderMacros;
    std::string entry = "main";
};
struct PipelineConfigBase {
    std::vector<ShaderStage> stages;
    std::vector<ImageBinding> images;
    std::vector<UniformBinding> uniformObjects;
    uint32_t pushConstantsSize = 0;
};

class PipelineBase {
public:
    virtual ~PipelineBase() { destroyObjects(); }
    PipelineBase(const PipelineBase&) = delete;
    PipelineBase& operator=(const PipelineBase&) = delete;

    // Antes tenías que repetir esto en Scenes.cpp y Renderer.cpp
    void bind(VkCommandBuffer cmd) const {
        vkCmdBindPipeline(cmd, bindPoint(), pipeline);
        const VkDescriptorSet* s = descriptors->getSets();
        vkCmdBindDescriptorSets(cmd, bindPoint(), layout, 0, descriptors->getSetCount(), s, 0, nullptr);
    }

    void pushConstants(VkCommandBuffer cmd, const void* dataSize, size_t pushSize, uint32_t offset = 0) const {
        vkCmdPushConstants(cmd, layout, pushStages(), offset, pushSize, dataSize);
    }

    void setUniform(const UniformBuffer& uniform, const uint32_t binding)
    {
        if (binding >= base.uniformObjects.size() ) throw std::invalid_argument("Binding out of range");
        descriptors->setUniform(binding,uniform);
    };
    void rebuild();
    //void updateDescriptors() { descriptors->update(); }


protected:
    PipelineBase(VulkanDevice* d, VkDescriptorPool p, PipelineConfigBase cfg);

    // Lo llaman los constructores de las subclases (no se puede llamar
    // a virtuales desde el constructor de la base)
    void build() {                       // Template Method
        createLayout();
        pipeline = createPipeline(layout);   // <- único paso que varía
    }

    virtual VkPipelineBindPoint bindPoint() const = 0;
    virtual VkShaderStageFlags  pushStages() const = 0;
    virtual VkPipeline          createPipeline(VkPipelineLayout) = 0;

    VulkanDevice* dev;
    std::unique_ptr<DescriptorBlock> descriptors;
    PipelineConfigBase base;
    VkPipelineLayout layout = VK_NULL_HANDLE;
    VkPipeline pipeline = VK_NULL_HANDLE;
private:
    void createLayout();
    void destroyObjects();
};

#endif //BASICSVULKAN_PIPELINEBASE_H
