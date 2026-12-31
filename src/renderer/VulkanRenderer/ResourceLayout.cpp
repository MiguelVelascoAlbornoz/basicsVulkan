//
// Created by migue on 28/12/2026.
//
#include "ResourceLayout.h"
#include "VulkanException.h"
#include "../common/ResourceBinding.h"
#include "../common/RendererException.h"
#include "../common/RendererException.h"
#include "VulkanConversions.h"

ResourceLayout::ResourceLayout(VkDevice device, std::vector<ResourceBinding> list): device(device), bindings(std::move(list)) {
    std::vector<VkDescriptorSetLayoutBinding> vk;


    for (const ResourceBinding& b : bindings) {
        VkShaderStageFlags stages =0;
        for (auto stage : b.stages)
        {
            stages = stages | toVk(stage);
        }
        vk.push_back({b.binding, toVk(b.type), 1,
                      stages, nullptr});
    }
    VkDescriptorSetLayoutCreateInfo info{};
    info.sType        = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
    info.bindingCount = static_cast<uint32_t>(vk.size());
    info.pBindings    = vk.data();
    VK_CHECK(vkCreateDescriptorSetLayout(device, &info, nullptr, &layout));
}

