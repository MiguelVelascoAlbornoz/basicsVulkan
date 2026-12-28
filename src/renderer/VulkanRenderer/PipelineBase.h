#pragma once
#include <stdexcept>
#include <vector>
#include "vulkan/vulkan_core.h"
#include "../Shader/ShaderStage.h"

class VulkanDevice;

struct PipelineConfigBase {
    std::vector<ShaderStage> stages;
    std::vector<VkDescriptorSetLayout> setLayouts;   // préstamo: los posee ResourceLayout
    uint32_t pushConstantsSize = 0;
};

class PipelineBase {
public:
    virtual ~PipelineBase() { destroyObjects(); }
    PipelineBase(const PipelineBase&) = delete;
    PipelineBase& operator=(const PipelineBase&) = delete;

    void bind(VkCommandBuffer cmd) const { vkCmdBindPipeline(cmd, bindPoint(), pipeline); }
    void bindSet(VkCommandBuffer cmd, uint32_t index, VkDescriptorSet set) const {
        vkCmdBindDescriptorSets(cmd, bindPoint(), layout, index, 1, &set, 0, nullptr);
    }
    void pushConstants(VkCommandBuffer cmd, const void* data, size_t size, uint32_t offset = 0) const {
        vkCmdPushConstants(cmd, layout, pushStages(), offset, static_cast<uint32_t>(size), data);
    }
    void rebuild();

protected:
    PipelineBase(VulkanDevice* d, PipelineConfigBase cfg) : dev(d), base(std::move(cfg)) {}

    void build() {
        createLayout();
        pipeline = createPipeline(layout);
    }
    virtual VkPipelineBindPoint bindPoint() const = 0;
    virtual VkShaderStageFlags  pushStages() const = 0;
    virtual VkPipeline          createPipeline(VkPipelineLayout) = 0;

    VulkanDevice* dev;
    PipelineConfigBase base;
    VkPipelineLayout layout = VK_NULL_HANDLE;
    VkPipeline pipeline = VK_NULL_HANDLE;
private:
    void createLayout();
    void destroyObjects();
};
