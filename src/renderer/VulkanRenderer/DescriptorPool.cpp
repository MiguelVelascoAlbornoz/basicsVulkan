#include "DescriptorPool.h"
#include "VulkanException.h"

DescriptorPool::DescriptorPool(VkDevice device,
                               const std::vector<VkDescriptorPoolSize>& poolSizes,
                               uint32_t maxSets,
                               VkDescriptorPoolCreateFlags flags)
    : device(device), flags(flags)
{
    VkDescriptorPoolCreateInfo info{};
    info.sType         = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    info.flags         = flags;
    info.maxSets       = maxSets;
    info.poolSizeCount = static_cast<uint32_t>(poolSizes.size());
    info.pPoolSizes    = poolSizes.data();

    VK_CHECK(vkCreateDescriptorPool(device, &info, nullptr, &pool));
}

DescriptorPool::~DescriptorPool()
{
    if (pool != VK_NULL_HANDLE) {
        vkDestroyDescriptorPool(device, pool, nullptr);
    }
}

VkDescriptorSet DescriptorPool::allocate(VkDescriptorSetLayout layout) const
{
    VkDescriptorSetAllocateInfo info{};
    info.sType              = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    info.descriptorPool     = pool;
    info.descriptorSetCount = 1;
    info.pSetLayouts        = &layout;

    VkDescriptorSet set = VK_NULL_HANDLE;
    VK_CHECK(vkAllocateDescriptorSets(device, &info, &set));
    return set;
}

void DescriptorPool::freeSet(VkDescriptorSet set) const
{
    if (!(flags & VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT)) {
        throw VulkanException("El pool no se creo con FREE_DESCRIPTOR_SET_BIT: no se pueden liberar sets individuales.",__FILE__,__LINE__);
    }
    VK_CHECK(vkFreeDescriptorSets(device, pool, 1, &set));
}

void DescriptorPool::reset() const
{
    VK_CHECK(vkResetDescriptorPool(device, pool, 0));
}
