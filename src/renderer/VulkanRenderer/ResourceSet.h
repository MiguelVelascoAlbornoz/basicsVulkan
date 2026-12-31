#pragma once
#include <set>
#include <vector>
#include <vulkan/vulkan.h>

enum class BindingType;
class ResourceLayout;
class UniformBuffer;
/** Un grupo de recursos concretos. Internamente, un VkDescriptorSet por frame en vuelo. */
class ResourceSet {
public:
    ResourceSet(VkDevice device, VkDescriptorPool pool, const ResourceLayout& layout);
    ~ResourceSet() { vkFreeDescriptorSets(device, pool, static_cast<uint32_t>(sets.size()), sets.data()); }
    ResourceSet(const ResourceSet&);
    ResourceSet& operator=(const ResourceSet&);

    /** La GPU no puede estar usando el set al llamar a esto. */
    void link(uint32_t binding, const UniformBuffer& buffer);
    void link(uint32_t binding, const VkDescriptorImageInfo& info,BindingType type);
    bool isComplete() const;
    const ResourceLayout& getLayout() const { return layout; }
    VkDescriptorSet get(uint32_t frame = 0) const { return sets[frame]; }

private:
    VkDevice device;
    VkDescriptorPool pool;
    const ResourceLayout& layout;
    std::vector<VkDescriptorSet> sets{};
    std::set<uint32_t> linked;
};

