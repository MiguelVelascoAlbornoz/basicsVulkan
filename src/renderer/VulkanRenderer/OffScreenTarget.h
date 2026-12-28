// OffscreenTarget.h  (interno del renderer, va junto a RenderTarget.h)
#pragma once
#include "../RenderTarget.h"
#include "vulkan/vulkan.h"
class VulkanDevice;

struct OffscreenDesc {
    VkExtent2D extent{};
    VkFormat colorFormat = VK_FORMAT_R8G8B8A8_UNORM;
    VkSampleCountFlagBits samples = VK_SAMPLE_COUNT_1_BIT;
    bool depth = true;
    bool sampledDepth = false;   // con MSAA el depth sigue siendo multisample (sampler2DMS)
};

/**
 * Posee imágenes, render pass, framebuffer y samplers. No conoce pipelines ni escenas.
 * Con MSAA resuelve el color dentro del render pass: colorView() es siempre de 1 sample.
 */
class OffscreenTarget final : public RenderTarget {
public:
    OffscreenTarget(VulkanDevice& device, const OffscreenDesc& desc);
    ~OffscreenTarget() override { destroy(); }
    OffscreenTarget(const OffscreenTarget&) = delete;
    OffscreenTarget& operator=(const OffscreenTarget&) = delete;

    VkRenderPass renderPass() const override { return pass; }
    VkFramebuffer framebuffer(uint32_t) const override { return fb; }
    VkExtent2D extent() const override { return desc.extent; }
    TargetSignature signature() const override {
        return { desc.colorFormat, depth.format, desc.samples };
    }

    // Tras resize/setSamples estas vistas cambian: hay que reescribir los descriptor sets.
    void resize(VkExtent2D newExtent);
    void setSamples(VkSampleCountFlagBits newSamples);

    VkImageView colorView() const { return multisampled() ? resolve.view : color.view; }
    VkImageView depthView() const { return depth.view; }
    VkSampler colorSampler() const { return linear; }
    VkSampler depthSampler() const { return nearest; }

private:
    struct Attachment {
        VkImage image = VK_NULL_HANDLE;
        VkDeviceMemory memory = VK_NULL_HANDLE;
        VkImageView view = VK_NULL_HANDLE;
        VkFormat format = VK_FORMAT_UNDEFINED;
    };

    bool multisampled() const { return desc.samples != VK_SAMPLE_COUNT_1_BIT; }
    void validate(const OffscreenDesc& d) const;
    void rebuild(const OffscreenDesc& newDesc);
    void create();
    void destroy() noexcept;
    void createAttachment(Attachment& a, VkFormat format, VkSampleCountFlagBits samples,
                          VkImageUsageFlags usage, VkImageAspectFlags aspect);
    void destroyAttachment(Attachment& a) noexcept;
    void createRenderPass();
    VkSampler createSampler(VkFilter filter) const;
    VkFormat findDepthFormat() const;

    VulkanDevice& device;
    OffscreenDesc desc;
    Attachment color, resolve, depth;
    VkRenderPass pass = VK_NULL_HANDLE;
    VkFramebuffer fb = VK_NULL_HANDLE;
    VkSampler linear = VK_NULL_HANDLE;
    VkSampler nearest = VK_NULL_HANDLE;
};