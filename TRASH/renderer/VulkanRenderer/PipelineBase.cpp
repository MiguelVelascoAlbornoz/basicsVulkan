#include "PipelineBase.h"
#include "VulkanDevice.h"
#include "VulkanException.h"

void PipelineBase::rebuild() {
    vkDeviceWaitIdle(dev->getDevice());
    destroyObjects();
    try {
        build();
    } catch (...) {
        destroyObjects();
        throw;
    }
}

void PipelineBase::createLayout() {
    VkPushConstantRange range{pushStages(), 0, base.pushConstantsSize};

    VkPipelineLayoutCreateInfo ci{};
    ci.sType          = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    ci.setLayoutCount = static_cast<uint32_t>(base.setLayouts.size());
    ci.pSetLayouts    = base.setLayouts.data();
    if (base.pushConstantsSize > 0) {
        ci.pushConstantRangeCount = 1;
        ci.pPushConstantRanges    = &range;
    }
    VK_CHECK(vkCreatePipelineLayout(dev->getDevice(), &ci, nullptr, &layout));
}

void PipelineBase::destroyObjects() {
    VkDevice d = dev->getDevice();
    if (pipeline != VK_NULL_HANDLE) { vkDestroyPipeline(d, pipeline, nullptr); pipeline = VK_NULL_HANDLE; }
    if (layout != VK_NULL_HANDLE)   { vkDestroyPipelineLayout(d, layout, nullptr); layout = VK_NULL_HANDLE; }
}
