//
// Created by Miguel on 21/12/2026.
//

#include "PipelineBase.h"

#include "VulkanDevice.h"
#include "VulkanException.h"

void PipelineBase::rebuild()
{
    vkDeviceWaitIdle(dev->getDevice());

    destroyObjects();
    try
    {
        build();
    } catch (...)
    {
        destroyObjects();
        throw;
    }
}

PipelineBase::PipelineBase(VulkanDevice* d, VkDescriptorPool p, PipelineConfigBase cfg)
        : dev(d), descriptors(new DescriptorBlock(d, p,cfg.uniformObjects,cfg.images)), base(std::move(cfg))
{

}

void PipelineBase::createLayout() {
    VkPushConstantRange range;
    range.stageFlags = pushStages();          // virtual: gráfico vs compute
    range.offset = 0;
    range.size = base.pushConstantsSize;

    VkDescriptorSetLayout setLayout = descriptors->getLayout();

    VkPipelineLayoutCreateInfo ci{};
    ci.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    ci.setLayoutCount = 1;
    ci.pSetLayouts = &setLayout;
    if (base.pushConstantsSize > 0) {
        ci.pushConstantRangeCount = 1;
        ci.pPushConstantRanges = &range;
    }
    VK_CHECK(vkCreatePipelineLayout(dev->getDevice(), &ci, nullptr, &layout));
}
void PipelineBase::destroyObjects() {
    VkDevice d = dev->getDevice();
    if (pipeline != VK_NULL_HANDLE) { vkDestroyPipeline(d, pipeline, nullptr); pipeline = VK_NULL_HANDLE; }
    if (layout   != VK_NULL_HANDLE) { vkDestroyPipelineLayout(d, layout, nullptr); layout = VK_NULL_HANDLE; }
    descriptors.reset();   // delete basicamente do DescriptorBlock
}
