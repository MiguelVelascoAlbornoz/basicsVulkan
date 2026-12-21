// VulkanException.h
#ifndef VULKAN_EXCEPTION_H
#define VULKAN_EXCEPTION_H

#include <vulkan/vulkan.h>
#include <stdexcept>
#include <string>

class VulkanException : public std::runtime_error {
public:
    VulkanException(const VkResult result, const char* call, const char* file, int line)
        : std::runtime_error(buildMessage(result, call, file, line)),
          result_(result) {}
    VulkanException(const std::string& message, const char* file, int line) : std::runtime_error(buildMessage(message, file, line)), result_(VK_ERROR_UNKNOWN)
    {
    }

    /** @brief Código original de Vulkan, por si quieres reaccionar a uno concreto. */
    [[nodiscard]] VkResult result() const noexcept { return result_; }

    /** @brief true si el error es recuperable recreando el swapchain (no es un fallo real). */
    [[nodiscard]] bool isSwapchainOutOfDate() const noexcept {
        return result_ == VK_ERROR_OUT_OF_DATE_KHR || result_ == VK_SUBOPTIMAL_KHR;
    }

    static const char* resultName(VkResult r) noexcept {
        switch (r) {
            case VK_SUCCESS:                        return "VK_SUCCESS";
            case VK_NOT_READY:                      return "VK_NOT_READY";
            case VK_TIMEOUT:                        return "VK_TIMEOUT";
            case VK_INCOMPLETE:                     return "VK_INCOMPLETE";
            case VK_ERROR_OUT_OF_HOST_MEMORY:       return "VK_ERROR_OUT_OF_HOST_MEMORY";
            case VK_ERROR_OUT_OF_DEVICE_MEMORY:     return "VK_ERROR_OUT_OF_DEVICE_MEMORY";
            case VK_ERROR_INITIALIZATION_FAILED:    return "VK_ERROR_INITIALIZATION_FAILED";
            case VK_ERROR_DEVICE_LOST:              return "VK_ERROR_DEVICE_LOST";
            case VK_ERROR_MEMORY_MAP_FAILED:        return "VK_ERROR_MEMORY_MAP_FAILED";
            case VK_ERROR_LAYER_NOT_PRESENT:        return "VK_ERROR_LAYER_NOT_PRESENT";
            case VK_ERROR_EXTENSION_NOT_PRESENT:    return "VK_ERROR_EXTENSION_NOT_PRESENT";
            case VK_ERROR_FEATURE_NOT_PRESENT:      return "VK_ERROR_FEATURE_NOT_PRESENT";
            case VK_ERROR_INCOMPATIBLE_DRIVER:      return "VK_ERROR_INCOMPATIBLE_DRIVER";
            case VK_ERROR_TOO_MANY_OBJECTS:         return "VK_ERROR_TOO_MANY_OBJECTS";
            case VK_ERROR_FORMAT_NOT_SUPPORTED:     return "VK_ERROR_FORMAT_NOT_SUPPORTED";
            case VK_ERROR_FRAGMENTED_POOL:          return "VK_ERROR_FRAGMENTED_POOL";
            case VK_ERROR_OUT_OF_POOL_MEMORY:       return "VK_ERROR_OUT_OF_POOL_MEMORY";
            case VK_ERROR_SURFACE_LOST_KHR:         return "VK_ERROR_SURFACE_LOST_KHR";
            case VK_ERROR_NATIVE_WINDOW_IN_USE_KHR: return "VK_ERROR_NATIVE_WINDOW_IN_USE_KHR";
            case VK_SUBOPTIMAL_KHR:                 return "VK_SUBOPTIMAL_KHR";
            case VK_ERROR_OUT_OF_DATE_KHR:          return "VK_ERROR_OUT_OF_DATE_KHR";
            default:                                return "VK_ERROR_UNKNOWN";
        }
    }

private:
    static std::string buildMessage(VkResult r, const char* call, const char* file, int line) {
        return std::string("(VULKAN) ") + call + " fallo con " + resultName(r) +
               " (" + std::to_string(static_cast<int>(r)) + ") en " + file + ":" + std::to_string(line);
    }
    static std::string buildMessage(std::string m, const char* file, int line) {
        return std::string("(VULKAN) ")+" Fallo con el mensaje \"" + m +
               "\" en " + file + ":" + std::to_string(line);
    }
    VkResult result_;
};

/** @brief Lanza VulkanException si la llamada no devuelve VK_SUCCESS. */
#define VK_CHECK(call)                                                          \
    do {                                                                        \
        const VkResult vkCheckResult_ = (call);                                 \
        if (vkCheckResult_ != VK_SUCCESS) {                                     \
            throw VulkanException(vkCheckResult_, #call, __FILE__, __LINE__);   \
        }                                                                       \
    } while (0)

#endif // VULKAN_EXCEPTION_H
