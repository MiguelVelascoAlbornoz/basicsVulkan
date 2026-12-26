#include "SwapChain.h"
#include <iostream>
#include <algorithm>
#include <optional>

#include "SurfaceUnavailableException.h"
#include "VulkanDevice.h"
#include "VulkanException.h"

SwapChain::SwapChain(VulkanDevice* vulkanDevice,VkSurfaceKHR surface,VkRenderPass renderPass,VkSurfaceFormatKHR chosenFormat )

{   

    this->vulkanDevice = vulkanDevice;
    VkPhysicalDevice physicalDevice = vulkanDevice->getPhysicalDevice();
    this->surface = surface;
   
    
    // Modos de presentación soportados
    uint32_t presentModeCount;
    vkGetPhysicalDeviceSurfacePresentModesKHR(physicalDevice, surface, &presentModeCount, nullptr);
    std::vector<VkPresentModeKHR> presentModes(presentModeCount);
    vkGetPhysicalDeviceSurfacePresentModesKHR(physicalDevice, surface, &presentModeCount, presentModes.data());

   
    swapchainFormat = chosenFormat;
    // Elegir modo de presentación (preferir MAILBOX, fallback FIFO)
    presentMode = VK_PRESENT_MODE_FIFO_KHR; // siempre disponible
    for (const auto& m : presentModes) {
        if (m == VK_PRESENT_MODE_MAILBOX_KHR) {
            presentMode = m;
            break;
        }
    }

    try
    {
        createSwapChain(surface, renderPass);
    } catch (...)
    {
        destroySwapChain();
        throw;
    }
    
}

void SwapChain::destroySwapChain()
{
    destroyFrameBuffers();
    for (auto imageView : swapchainImageViews)
        vkDestroyImageView(vulkanDevice->getDevice(), imageView, nullptr);
    swapchainImageViews.clear();

    vkDestroySwapchainKHR(vulkanDevice->getDevice(), swapchain, nullptr);
    swapchain = VK_NULL_HANDLE;
}

SwapChain::~SwapChain()
{
    destroySwapChain();
}
void SwapChain::createImageViews()
{
    VkDevice device = vulkanDevice->getDevice();

    swapchainImageViews.resize(swapchainImages.size());

    for (size_t i = 0; i < swapchainImages.size(); i++)
    {
        VkImageViewCreateInfo viewInfo{};
        viewInfo.sType    = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
        viewInfo.image    = swapchainImages[i];
        viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
        viewInfo.format   = swapchainFormat.format;

        // Sin swizzle, cada canal mapea a sí mismo
        viewInfo.components.r = VK_COMPONENT_SWIZZLE_IDENTITY;
        viewInfo.components.g = VK_COMPONENT_SWIZZLE_IDENTITY;
        viewInfo.components.b = VK_COMPONENT_SWIZZLE_IDENTITY;
        viewInfo.components.a = VK_COMPONENT_SWIZZLE_IDENTITY;

        // Qué parte de la imagen describe esta vista
        viewInfo.subresourceRange.aspectMask     = VK_IMAGE_ASPECT_COLOR_BIT;
        viewInfo.subresourceRange.baseMipLevel   = 0;
        viewInfo.subresourceRange.levelCount     = 1;
        viewInfo.subresourceRange.baseArrayLayer = 0;
        viewInfo.subresourceRange.layerCount     = 1;

        VK_CHECK(vkCreateImageView(device, &viewInfo, nullptr, &swapchainImageViews[i]));
    }
    #ifdef _DEBUG
    std::cout << ("(VULKAN) image views creados correctamente.") << std::endl;
    #endif
}
void SwapChain::recreateSwapChain(VkRenderPass renderPass, VkSurfaceKHR surface)
{
    VkSurfaceCapabilitiesKHR caps;
    VK_CHECK(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(
        vulkanDevice->getPhysicalDevice(), surface, &caps));
    // Quando la ventana es minimizada el tamaño queda como 0x0
    //Con este exception el renderer sabe que por ahora no se puede recrear el swapChain y lo volvera a intentar despues.
    if (caps.currentExtent.width == 0 || caps.currentExtent.height == 0)
        throw SurfaceUnavailableException();

    destroySwapChain();
    createSwapChain(surface, renderPass);
}
void SwapChain::createFramebuffers(VkRenderPass renderPass)
{
    VkDevice device = vulkanDevice->getDevice();
    // Un framebuffer por cada image view de la swapchain
    swapchainFramebuffers.resize(swapchainImageViews.size());

    for (size_t i = 0; i < swapchainImageViews.size(); i++) {

        VkImageView attachments[] = {
            swapchainImageViews[i]
        };

        VkFramebufferCreateInfo framebufferInfo{};
        framebufferInfo.sType           = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
        framebufferInfo.renderPass      = renderPass;           // debe ser compatible con este render pass
        framebufferInfo.attachmentCount = 1;
        framebufferInfo.pAttachments    = attachments;
        framebufferInfo.width           = swapchainExtent.width;
        framebufferInfo.height          = swapchainExtent.height;
        framebufferInfo.layers          = 1;

         VK_CHECK(vkCreateFramebuffer(device, &framebufferInfo, nullptr, &swapchainFramebuffers[i]));
    }

    #ifdef _DEBUG
    std::cout <<("(VULKAN) framebuffers creados correctamente.") << std::endl;
    #endif
}
void SwapChain::createSwapChain(VkSurfaceKHR surface, VkRenderPass renderPass)
{
    // Capacidades de la surface
    VkSurfaceCapabilitiesKHR capabilities;
    VK_CHECK(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(vulkanDevice->getPhysicalDevice(), surface, &capabilities));

    // Tamaño del swapchain
    VkExtent2D extent = capabilities.currentExtent;
    if (extent.width == UINT32_MAX) {
        // Plataforma sin tamaño fijo: fallback razonable
        extent.width  = std::clamp(1280u, capabilities.minImageExtent.width,  capabilities.maxImageExtent.width);
        extent.height = std::clamp(720u,  capabilities.minImageExtent.height, capabilities.maxImageExtent.height);
    }
    uint32_t minImageCount = capabilities.minImageCount + 1; // +1 para triple buffering
    if (capabilities.maxImageCount > 0 && minImageCount > capabilities.maxImageCount) {
        minImageCount = capabilities.maxImageCount;
    }
    VkSwapchainCreateInfoKHR createInfo{};
    createInfo.sType            = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
    createInfo.surface          = surface;
    createInfo.minImageCount    = minImageCount;
    createInfo.imageFormat      = swapchainFormat.format;
    createInfo.imageColorSpace  = swapchainFormat.colorSpace;
    createInfo.imageExtent      = extent;
    createInfo.imageArrayLayers = 1;
    createInfo.imageUsage       = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    createInfo.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE; // graphics y present son la misma familia
    createInfo.preTransform     = capabilities.currentTransform;
    createInfo.compositeAlpha   = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    createInfo.presentMode      = presentMode;
    createInfo.clipped          = VK_TRUE;
    createInfo.oldSwapchain     = VK_NULL_HANDLE;

    VK_CHECK(vkCreateSwapchainKHR(vulkanDevice->getDevice(), &createInfo, nullptr, &swapchain));
    uint32_t imageCount = swapchainImageViews.size();

    // Obtener las imágenes del swapchain
    VK_CHECK(vkGetSwapchainImagesKHR(vulkanDevice->getDevice(), swapchain, &imageCount, nullptr));
    swapchainImages.resize(imageCount);
    VK_CHECK(vkGetSwapchainImagesKHR(vulkanDevice->getDevice(), swapchain, &imageCount, swapchainImages.data()));

    // Guardar formato y extent para usarlos después

    swapchainExtent = extent;

    #ifdef _DEBUG
    std::cout << "(VULKAN) Swapchain creado: " << extent.width << "x" << extent.height << ", " << imageCount << " imagenes" << std::endl;
    #endif


    createImageViews();

    createFramebuffers(renderPass);
}
void SwapChain::destroyFrameBuffers()
{
    for (const auto framebuffer : swapchainFramebuffers) {
        vkDestroyFramebuffer(vulkanDevice->getDevice(), framebuffer, nullptr);
    }
    swapchainFramebuffers.clear();
}

std::optional<uint32_t> SwapChain::acquireNextImage(VkSemaphore imageAvailable)
{
    uint32_t index;
    const VkResult r = vkAcquireNextImageKHR(vulkanDevice->getDevice(), swapchain, UINT64_MAX,
                                       imageAvailable, VK_NULL_HANDLE, &index);
    if (r == VK_ERROR_OUT_OF_DATE_KHR) return std::nullopt;   // hay que recrear
    if (r != VK_SUCCESS && r != VK_SUBOPTIMAL_KHR)
        throw VulkanException(r, "vkAcquireNextImageKHR", __FILE__, __LINE__);
    return index;                                             // SUBOPTIMAL sigue siendo usable
}

[[nodiscard]] bool SwapChain::presentImage(uint32_t imageIndex, VkSemaphore renderFinished)
{
    VkPresentInfoKHR presentInfo{};
    presentInfo.sType              = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
    presentInfo.waitSemaphoreCount = 1;
    presentInfo.pWaitSemaphores    = &renderFinished;
    presentInfo.swapchainCount     = 1;
    presentInfo.pSwapchains        = &swapchain;
    presentInfo.pImageIndices      = &imageIndex;

    VkResult r = vulkanDevice->presentKHR(&presentInfo);

    if (r == VK_ERROR_OUT_OF_DATE_KHR || r == VK_SUBOPTIMAL_KHR) return false; // hay que recrear
    if (r != VK_SUCCESS)
        throw VulkanException(r, "vkQueuePresentKHR", __FILE__, __LINE__);
    return true;
}