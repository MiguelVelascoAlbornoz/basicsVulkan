// VulkanImage.h  (interno del renderer)
#pragma once
#include "vulkan/vulkan_core.h"

class VulkanDevice;

struct VulkanImageDesc {
    VkExtent2D extent{};
    VkFormat format = VK_FORMAT_UNDEFINED;
    VkImageUsageFlags usage = 0;
    VkImageAspectFlags aspect = VK_IMAGE_ASPECT_COLOR_BIT;
    VkSampleCountFlagBits samples = VK_SAMPLE_COUNT_1_BIT;
};

/** Posee VkImage + memoria + view. No posee sampler: eso es "como se lee", no la imagen. */
class VulkanImage {
public:
    VulkanImage(VulkanDevice& device, const VulkanImageDesc& desc);
    ~VulkanImage() { destroy(); }
    VulkanImage(const VulkanImage&) = delete;
    VulkanImage& operator=(const VulkanImage&) = delete;

    VkImage get() const { return image; }
    VkImageView view() const { return imageView; }
    VkFormat format() const { return imageFormat; }

private:
    void create(const VulkanImageDesc& desc);
    void destroy() noexcept;

    VulkanDevice& device;
    VkImage image = VK_NULL_HANDLE;
    VkDeviceMemory memory = VK_NULL_HANDLE;
    VkImageView imageView = VK_NULL_HANDLE;
    VkFormat imageFormat = VK_FORMAT_UNDEFINED;
};