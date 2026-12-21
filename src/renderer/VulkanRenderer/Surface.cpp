// Debe ir ANTES de cualquier include que arrastre vulkan.h.
// Lo ideal es definirlo en CMake: target_compile_definitions(tu_target PRIVATE VK_USE_PLATFORM_WIN32_KHR)
#ifndef VK_USE_PLATFORM_WIN32_KHR
#define VK_USE_PLATFORM_WIN32_KHR
#endif

#include "Surface.h"
#include "VulkanException.h"

#define WIN32_LEAN_AND_MEAN

#include <windows.h>
#include <vulkan/vulkan_win32.h>

Surface::Surface(VkInstance instance, void* windowHandle, void* windowInstance)
    : instance(instance)
{
    VkWin32SurfaceCreateInfoKHR ci{};
    ci.sType     = VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR;
    ci.hwnd      = static_cast<HWND>(windowHandle);
    ci.hinstance = static_cast<HINSTANCE>(windowInstance);

    VK_CHECK(vkCreateWin32SurfaceKHR(instance, &ci, nullptr, &surface));
}

Surface::~Surface()
{
    if (surface != VK_NULL_HANDLE) {
        vkDestroySurfaceKHR(instance, surface, nullptr);
    }
}

std::vector<VkSurfaceFormatKHR> Surface::getFormats(VkPhysicalDevice physicalDevice) const
{
    uint32_t count = 0;
    VK_CHECK(vkGetPhysicalDeviceSurfaceFormatsKHR(physicalDevice, surface, &count, nullptr));

    std::vector<VkSurfaceFormatKHR> formats(count);
    VK_CHECK(vkGetPhysicalDeviceSurfaceFormatsKHR(physicalDevice, surface, &count, formats.data()));
    return formats;
}

VkSurfaceFormatKHR Surface::chooseFormat(VkPhysicalDevice physicalDevice, VkFormat preferredFormat) const
{
    const auto formats = getFormats(physicalDevice);
    if (formats.empty()) {
        throw VulkanException("La surface no ofrece ningun formato disponible.",__FILE__,__LINE__);
    }

    for (const auto& f : formats) {
        if (f.format == preferredFormat && f.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
            return f;
        }
    }
    return formats[0]; // fallback
}
