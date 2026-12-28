#pragma once
#include <vector>
#include "vulkan/vulkan_core.h"
struct ResourceBinding;

/** La forma de un set: qué bindings tiene. */
class ResourceLayout {
public:
    ResourceLayout(VkDevice device, std::vector<ResourceBinding> list);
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

