#pragma once
#include <map>

#include "common/SamplerSettings.h"
#include "vulkan/vulkan_core.h"
#include "VulkanRenderer/VulkanException.h"
#include "common/SamplerSettings.h"
class SamplerCache {
public:
    explicit SamplerCache(VkDevice device) : device(device) {}
    ~SamplerCache() { for (auto& [s, sampler] : samplers) vkDestroySampler(device, sampler, nullptr); }
    SamplerCache(const SamplerCache&) = delete;
    SamplerCache& operator=(const SamplerCache&) = delete;

    VkSampler get(const SamplerSettings& s) {
        if (auto it = samplers.find(s); it != samplers.end()) return it->second;

        VkSamplerCreateInfo info{};
        info.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
        info.magFilter = info.minFilter =
            s.filter == Filter::Linear ? VK_FILTER_LINEAR : VK_FILTER_NEAREST;
        info.addressModeU = info.addressModeV = info.addressModeW =
            s.address == AddressMode::Repeat         ? VK_SAMPLER_ADDRESS_MODE_REPEAT :
            s.address == AddressMode::MirroredRepeat ? VK_SAMPLER_ADDRESS_MODE_MIRRORED_REPEAT :
                                                       VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
        VkSampler sampler = VK_NULL_HANDLE;
        VK_CHECK(vkCreateSampler(device, &info, nullptr, &sampler));
        return samplers.emplace(s, sampler).first->second;
    }
private:
    VkDevice device;
    std::map<SamplerSettings, VkSampler> samplers;
};
