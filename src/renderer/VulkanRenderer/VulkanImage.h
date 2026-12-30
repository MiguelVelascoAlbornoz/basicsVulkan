// VulkanImage.h  (interno del renderer)
#pragma once
#include <span>

#include "vulkan/vulkan_core.h"
#include "../common/Image.h"
class VulkanDevice;

struct VulkanImageDesc {
    int width,height;
    int channels;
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
    void transition(VkCommandBuffer cmd, ImageState next);
    /**
     *
     * @param data must have width*height*channels bytes
     */
    void loadImage(std::span<std::byte> data);
    VkDescriptorImageInfo descriptorInfo(VkSampler sampler, ImageState state) const;
    VkImageUsageFlags usageFlags() const { return usage; }
private:
    // en VulkanImage
    VkImageAspectFlags aspect = VK_IMAGE_ASPECT_COLOR_BIT;
    VkImageUsageFlags usage = 0;
    ImageState state = ImageState::Undefined;

    void assume(ImageState s) { state = s; }   // cuando un render pass ya cambió el layout
    VulkanImageDesc desc;
    void create(const VulkanImageDesc& desc);
    void destroy() noexcept;


    VkImageLayout imageLayout;
    VulkanDevice& device;
    VkImage image = VK_NULL_HANDLE;
    VkDeviceMemory memory = VK_NULL_HANDLE;
    VkImageView imageView = VK_NULL_HANDLE;
    VkFormat imageFormat = VK_FORMAT_UNDEFINED;
    size_t imageSize;
};