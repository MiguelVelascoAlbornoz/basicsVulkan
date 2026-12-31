// RenderTarget.h  (interno del renderer)
#pragma once
#include <array>
#include <memory>
#include <vulkan/vulkan.h>

enum class TargetImage;
class SwapChain;
class FrameBufferObject;
struct TargetSignature {
    VkFormat color;
    VkFormat depth;                  // VK_FORMAT_UNDEFINED si no hay
    VkSampleCountFlagBits samples;
    bool operator==(const TargetSignature&) const = default;
    static size_t hash(const TargetSignature& s)
    {
        size_t h = std::hash<int>{}(s.color);
        h = h * 31 + std::hash<int>{}(s.depth);
        h = h * 31 + std::hash<int>{}(s.samples);
        return h;
    }
};

class RenderTarget {
public:
    virtual void resize(VkExtent2D newExtent) = 0;
    virtual ~RenderTarget() = default;
    void setClearColor(float r, float g, float b, float a = 1.0f) {
        clearColor = {{r, g, b, a}};
    }
    virtual VkRenderPass renderPass() const = 0;
    virtual VkFramebuffer framebuffer(uint32_t imageIndex) const = 0;
    virtual VkExtent2D extent() const = 0;
    virtual TargetSignature signature() const = 0;


    virtual VkDescriptorImageInfo descriptorInfo(TargetImage, VkSampler sampler) const;


    void end(VkCommandBuffer cmd) const { vkCmdEndRenderPass(cmd); }
    void begin(VkCommandBuffer cmd, uint32_t imageIndex) const {
        std::array<VkClearValue, 2> clears{};
        clears[0].color        = clearColor;
        clears[1].depthStencil = {1.0f, 0};

        const VkExtent2D size = extent();
        VkRenderPassBeginInfo info{};
        info.sType             = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
        info.renderPass        = renderPass();
        info.framebuffer       = framebuffer(imageIndex);
        info.renderArea.extent = size;
        info.clearValueCount   = signature().depth == VK_FORMAT_UNDEFINED ? 1u : 2u;
        info.pClearValues      = clears.data();


        vkCmdBeginRenderPass(cmd, &info, VK_SUBPASS_CONTENTS_INLINE);

        const VkViewport viewport{ 0.0f, 0.0f, static_cast<float>(size.width),
                                   static_cast<float>(size.height), 0.0f, 1.0f };
        const VkRect2D scissor{ {0, 0}, size };
        vkCmdSetViewport(cmd, 0, 1, &viewport);
        vkCmdSetScissor(cmd, 0, 1, &scissor);

    }
private:
    VkClearColorValue clearColor = {{0.0f, 0.0f, 0.0f, 1.0f}};
};



class ScreenTarget : public RenderTarget {
public:

    ScreenTarget(SwapChain& swapChain, VkRenderPass pass) : swapChain(swapChain), pass(pass) {}
    void resize(VkExtent2D newExtent) override{(void)newExtent;}
    VkRenderPass renderPass() const override { return pass; }
    VkFramebuffer framebuffer(uint32_t imageIndex) const override;
    VkExtent2D extent() const override;
    TargetSignature signature() const override;
private:

    SwapChain& swapChain;
    VkRenderPass pass;
};