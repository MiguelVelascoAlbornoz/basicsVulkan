#include "VulkanImage.h"

#include "VulkanDevice.h"
#include "VulkanException.h"

VulkanImage::VulkanImage(VulkanDevice& device, const VulkanImageDesc& desc) : device(device)
{
    try {
        create(desc);
    } catch (...) {
        destroy();
        throw;
    }
}

void VulkanImage::create(const VulkanImageDesc& desc)
{

    const VkDevice dev = device.getDevice();

    switch (desc.channels)
    {
    case 1: imageFormat = VK_FORMAT_R8_UNORM;break;
    case 2: imageFormat = VK_FORMAT_R8G8_UNORM;break;
    case 4: imageFormat = VK_FORMAT_R8G8B8A8_UNORM;break;
    default: throw std::invalid_argument("Not supported channels count: 3");
    }
    imageSize = desc.width * desc.height * desc.channels;
    VkImageCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    info.imageType = VK_IMAGE_TYPE_2D;
    info.format = imageFormat;
    info.extent = { desc.width, desc.height, 1 };
    info.mipLevels = 1;
    info.arrayLayers = 1;
    info.samples = desc.samples;
    info.tiling = VK_IMAGE_TILING_OPTIMAL;
    info.usage = desc.usage;
    info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    info.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    imageLayout = VK_IMAGE_LAYOUT_UNDEFINED;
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
    view.format = imageFormat;
    view.subresourceRange = { desc.aspect, 0, 1, 0, 1 };
    VK_CHECK(vkCreateImageView(dev, &view, nullptr, &imageView));
    this->desc = std::move(desc);
}

void VulkanImage::destroy() noexcept
{
    const VkDevice dev = device.getDevice();
    vkDestroyImageView(dev, imageView, nullptr);
    vkDestroyImage(dev, image, nullptr);
    vkFreeMemory(dev, memory, nullptr);
}
void VulkanImage::loadImage(unsigned char* data)
{
    if (!(desc.usage & VK_IMAGE_USAGE_TRANSFER_DST_BIT) ||!(desc.usage & VK_IMAGE_USAGE_SAMPLED_BIT) ){
        throw std::runtime_error("VulkanImage::loadImage(): Image usage not supported");
    }
    VkBuffer staging; VkDeviceMemory stagingMem;
    device.createBuffer(imageSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, staging, stagingMem);

    void* mapped;
    vkMapMemory(device.getDevice(), stagingMem, 0, imageSize, 0, &mapped);
    memcpy(mapped, data, imageSize);
    vkUnmapMemory(device.getDevice(), stagingMem);
    VkCommandBuffer cmd = device.beginSingleTimeCommands();

    transitionLayout(cmd, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
        VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);
    device.endSingleTimeCommands(cmd);

    device.copyBufferToImage(staging, image, desc.width, desc.height);

    cmd = device.beginSingleTimeCommands();
    transitionLayout(cmd, imageLayout,
        VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT);
    device.endSingleTimeCommands(cmd);

    vkDestroyBuffer(device.getDevice(), staging, nullptr);
    vkFreeMemory(device.getDevice(), stagingMem, nullptr);
}
VkDescriptorImageInfo VulkanImage::descriptorInfo(VkSampler sampler) const
{

    return { .sampler = sampler, .imageView = imageView, .imageLayout = imageLayout };
}

void VulkanImage::transitionLayout(VkCommandBuffer cmd, VkImageLayout newLayout,
                             VkPipelineStageFlags srcStage, VkPipelineStageFlags dstStage)
{
    VkImageMemoryBarrier barrier{};
    barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    barrier.oldLayout = imageLayout;      // <-- ya no lo tienes que pasar tú
    barrier.newLayout = newLayout;
    barrier.image = image;
    barrier.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
    // srcAccessMask/dstAccessMask según el par de layouts — puedes tabular los casos
    // comunes (UNDEFINED->TRANSFER_DST, TRANSFER_DST->SHADER_READ_ONLY, ->GENERAL, etc.)

    vkCmdPipelineBarrier(cmd, srcStage, dstStage, 0, 0, nullptr, 0, nullptr, 1, &barrier);
    imageLayout = newLayout; // se actualiza el estado
}