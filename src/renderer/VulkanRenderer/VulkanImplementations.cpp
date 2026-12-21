
#define VK_USE_PLATFORM_WIN32_KHR
#include <windows.h>

#include "VulkanRenderer.h"
#include <iostream>

#include "FrameSync.h"
#include "RenderPass.h"
#include "Surface.h"
#include "VulkanDevice.h"
#include "SwapChain.h"
#include "VulkanException.h"
#include "vulkan/vulkan_win32.h"

void VulkanRenderer::createVulkanInstance()
{
    /**
     * Create Vulkan instance
     */
    // Extensions necesarias para SDL3
    uint32_t layerCount;
    vkEnumerateInstanceLayerProperties(&layerCount, nullptr);

    std::vector<VkLayerProperties> layers(layerCount);
    vkEnumerateInstanceLayerProperties(&layerCount, layers.data());
    std::string layerName;
    std::vector<const char*> validationLayers;
#ifdef _DEBUG
    for (const auto& layer : layers) {
        std::cout << "(VULKAN) Available layer: " << layer.layerName << std::endl;
        if (layer.layerName == std::string("VK_LAYER_KHRONOS_validation")) {
            validationLayers.push_back(layer.layerName);
        }
    }
#endif

    std::vector<const char*> extensions = {
        VK_KHR_SURFACE_EXTENSION_NAME,
        VK_KHR_WIN32_SURFACE_EXTENSION_NAME
    };

#ifdef _DEBUG
    std::cout << "(VULKAN) Extensions:" << std::endl;
    for (const char* ext : extensions) {
        std::cout << " - " << ext << std::endl;
    }
#endif

    VkApplicationInfo appInfo{};
    appInfo.sType      = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    appInfo.pApplicationName   = PROJECT_NAME;
    //appInfo.applicationVersion = VK_MAKE_VERSION(1, 0, 0);
    appInfo.pEngineName        = "BasicsVulkan";
    appInfo.engineVersion      = VK_MAKE_VERSION(1, 0, 0);
    appInfo.apiVersion         = VK_API_VERSION_1_0;

    VkInstanceCreateInfo createInfo{};
    createInfo.sType                   = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    createInfo.pApplicationInfo        = &appInfo;
    createInfo.enabledExtensionCount   = extensions.size();
    createInfo.ppEnabledExtensionNames = extensions.data();
    createInfo.enabledLayerCount =
        static_cast<uint32_t>(validationLayers.size());

    createInfo.ppEnabledLayerNames =
        validationLayers.data();


    VK_CHECK(vkCreateInstance(&createInfo, nullptr, &instance));

#ifdef _DEBUG
        std::cout << "(VULKAN) Vulkan está disponible!\n";
#endif

}

void VulkanRenderer::recreateSwapChain()
{
    VK_CHECK(vkDeviceWaitIdle(vulkanDevice->getDevice())); // Esperar a que el dispositivo esté inactivo antes de recrear el swapchain
    swapChain->recreateSwapChain(renderPass->get(),surface->get());
    frameSync->onSwapChainRecreated(swapChain->getImageCount());
}

