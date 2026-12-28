#include "UniformBuffer.h"
#include "VulkanException.h"
#include "VulkanDevice.h"

UniformBuffer::~UniformBuffer() {
    vkDestroyBuffer(dev->getDevice(), buffer, nullptr);
    vkFreeMemory(dev->getDevice(), memory, nullptr);  // también desmapea
}

UniformBuffer::UniformBuffer(VulkanDevice* d, VkDeviceSize size, uint32_t frames)
    : dev(d), size(size), shadow(size) {
    VkPhysicalDeviceProperties p;
    vkGetPhysicalDeviceProperties(d->getPhysicalDevice(), &p);
    const VkDeviceSize a = p.limits.minUniformBufferOffsetAlignment;
    stride = (size + a - 1) / a * a;
    d->createBuffer(stride * frames, VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
        buffer, memory);
    VK_CHECK(vkMapMemory(d->getDevice(), memory, 0, VK_WHOLE_SIZE, 0, &mapped));
}
