//
// Created by Miguel on 21/12/2026.
//

#ifndef BASICSVULKAN_SHADERMODULE_H
#define BASICSVULKAN_SHADERMODULE_H
#include <vector>

#include "VulkanException.h"
#include "vulkan/vulkan_core.h"


class ShaderModule {
public:
    ShaderModule(VkDevice dev, const std::vector<char>& code) : dev(dev) {
        VkShaderModuleCreateInfo ci{};
        ci.sType    = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
        ci.codeSize = code.size();
        ci.pCode    = reinterpret_cast<const uint32_t*>(code.data());
        VK_CHECK(vkCreateShaderModule(dev, &ci, nullptr, &module));
    }
    ~ShaderModule() {
        if (module != VK_NULL_HANDLE) vkDestroyShaderModule(dev, module, nullptr);
    }

    // No copiable: dos objetos destruirían el mismo handle
    ShaderModule(const ShaderModule&) = delete;
    ShaderModule& operator=(const ShaderModule&) = delete;

    VkShaderModule get() const { return module; }


private:
    VkDevice dev;
    VkShaderModule module = VK_NULL_HANDLE;
};

#endif //BASICSVULKAN_SHADERMODULE_H
