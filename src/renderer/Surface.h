/**
 * @file Surface.h
 * @brief Wrapper RAII de VkSurfaceKHR. Es la única clase que conoce la plataforma (Win32).
 */
#ifndef SURFACE_H
#define SURFACE_H

#include <vulkan/vulkan.h>
#include <vector>

/**
 * @brief Posee un VkSurfaceKHR y lo destruye al salir de ámbito.
 * @note El VkInstance usado en el constructor debe sobrevivir a esta Surface.
 */
class Surface {
public:
    /**
     * @param instance        Instancia de Vulkan (préstamo, no se destruye aquí).
     * @param windowHandle    HWND en Windows.
     * @param windowInstance  HINSTANCE en Windows.
     * @throws VulkanException si no se puede crear la surface.
     */
    Surface(VkInstance instance, void* windowHandle, void* windowInstance);
    ~Surface();

    Surface(const Surface&)            = delete;
    Surface& operator=(const Surface&) = delete;
    Surface(Surface&&)                 = delete;
    Surface& operator=(Surface&&)      = delete;

    [[nodiscard]] VkSurfaceKHR get() const noexcept { return surface; }

    /// @brief Formatos que soporta esta surface en la GPU dada.
    [[nodiscard]] std::vector<VkSurfaceFormatKHR> getFormats(VkPhysicalDevice physicalDevice) const;

    /**
     * @brief Elige el formato de la swapchain: el preferido (con espacio de color sRGB no lineal) o, si no existe, el primero disponible.
     * @throws VulkanException si la surface no ofrece ningún formato.
     */
    [[nodiscard]] VkSurfaceFormatKHR chooseFormat(
        VkPhysicalDevice physicalDevice,
        VkFormat preferredFormat = VK_FORMAT_A2B10G10R10_UNORM_PACK32) const;

private:
    /// @brief Instancia de Vulkan, punto de entrada a la API.
    VkInstance instance = VK_NULL_HANDLE;

    /// @brief Superficie de presentación, vincula Vulkan con la ventana de SDL.
    VkSurfaceKHR surface = VK_NULL_HANDLE;
};

#endif // SURFACE_H
