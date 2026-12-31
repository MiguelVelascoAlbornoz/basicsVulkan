// include: common/VulkanInterop.h
#pragma once


#include <functional>

#include <vulkan/vulkan_core.h>

class Renderer;

struct VulkanNativeHandles
{

    VkInstance instance;
    VkPhysicalDevice physicalDevice;
    VkDevice device;
    VkQueue graphicsQueue;
    uint32_t graphicsQueueFamily;
    VkRenderPass screenRenderPass;
    uint32_t swapchainImageCount;


};;
struct VulkanInterop
{

    static VulkanNativeHandles getHandles(Renderer& renderer);
    static void setOverlay(Renderer& renderer, std::function<void(VkCommandBuffer)> overlay);

};
