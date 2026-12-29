#include "VulkanImage.h"

#include "VulkanDevice.h"
#include "VulkanException.h"

VulkanImage::VulkanImage(VulkanDevice& device, const VulkanImageDesc& desc) : device(device)
{
    try {
        create(desc);
    } catch (...) {
        destroy();   // si el constructor lanza, el destructor no se ejecuta
        throw;
    }
}

void VulkanImage::create(const VulkanImageDesc& desc)
{
    const VkDevice dev = device.getDevice();
    imageFormat = desc.format;

    VkImageCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    info.imageType = VK_IMAGE_TYPE_2D;
    info.format = desc.format;
    info.extent = { desc.extent.width, desc.extent.height, 1 };
    info.mipLevels = 1;
    info.arrayLayers = 1;
    info.samples = desc.samples;
    info.tiling = VK_IMAGE_TILING_OPTIMAL;
    info.usage = desc.usage;
    info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    info.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    VK_CHECK(vkCreateImage(dev, &info, nullptr, &image));

    VkMemoryRequirements req;
    vkGetImageMemoryRequirements(dev, image, &req);
    VkMemoryAllocateInfo alloc{};
    alloc.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    alloc.allocationSize = req.size;
    alloc.memoryTypeIndex = device.findMemoryType(req.memoryTypeBits,
                                                  VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    VK_CHECK(vkAllocateMemory(dev, &alloc, nullptr, &memory));
    VK_CHECK(vkBindImageMemory(dev, image, memory, 0));

    VkImageViewCreateInfo view{};
    view.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    view.image = image;
    view.viewType = VK_IMAGE_VIEW_TYPE_2D;
    view.format = desc.format;
    view.subresourceRange = { desc.aspect, 0, 1, 0, 1 };
    VK_CHECK(vkCreateImageView(dev, &view, nullptr, &imageView));
}

void VulkanImage::destroy() noexcept
{
    const VkDevice dev = device.getDevice();
    vkDestroyImageView(dev, imageView, nullptr);
    vkDestroyImage(dev, image, nullptr);
    vkFreeMemory(dev, memory, nullptr);
}