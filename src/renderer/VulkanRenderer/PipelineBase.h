//
// Created by Miguel on 21/12/2026.
//

#ifndef BASICSVULKAN_PIPELINEBASE_H
#define BASICSVULKAN_PIPELINEBASE_H

#include <memory>
#include <string>
#include <vector>

#include "DescriptorBlock.h"
#include "vulkan/vulkan_core.h"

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
        VkDescriptorSet s = descriptors->getSet();
        vkCmdBindDescriptorSets(cmd, bindPoint(), layout, 0, 1, &s, 0, nullptr);
    }

    template<typename T>
    void pushConstants(VkCommandBuffer cmd, const T& data, uint32_t offset = 0) const {
        vkCmdPushConstants(cmd, layout, pushStages(), offset, sizeof(T), &data);
    }

    void rebuild();
    void updateDescriptors() { descriptors->update(); }


protected:
    PipelineBase(VulkanDevice* d, VkDescriptorPool p, PipelineConfigBase cfg)
        : dev(d), descriptors(new DescriptorBlock(d, p,cfg.uniformObjects,cfg.images)), base(std::move(cfg)) {}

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
