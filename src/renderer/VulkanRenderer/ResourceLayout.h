#pragma once
#include <vector>
#include "vulkan/vulkan_core.h"
#include "VulkanException.h"
#include "../common/ResourceBinding.h"
#include "../common/RendererException.h"

/** La forma de un set: qué bindings tiene. */
class ResourceLayout {
public:
    ResourceLayout(VkDevice device, std::vector<ResourceBinding> list) : device(device), bindings(std::move(list)) {
        std::vector<VkDescriptorSetLayoutBinding> vk;
        for (const ResourceBinding& b : bindings) {
            vk.push_back({b.binding, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1,
                          VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, nullptr});
        }
        VkDescriptorSetLayoutCreateInfo info{};
        info.sType        = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
        info.bindingCount = static_cast<uint32_t>(vk.size());
        info.pBindings    = vk.data();
        VK_CHECK(vkCreateDescriptorSetLayout(device, &info, nullptr, &layout));
    }
    ~ResourceLayout() { vkDestroyDescriptorSetLayout(device, layout, nullptr); }
    ResourceLayout(const ResourceLayout&) = delete;
    ResourceLayout& operator=(const ResourceLayout&) = delete;

    VkDescriptorSetLayout get() const { return layout; }
    const std::vector<ResourceBinding>& getBindings() const { return bindings; }

private:
    VkDevice device;
    std::vector<ResourceBinding> bindings;
    VkDescriptorSetLayout layout = VK_NULL_HANDLE;
};
