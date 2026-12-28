//
// Created by Miguel on 22/12/2026.
//

#include "RenderTarget.h"
#include "VulkanRenderer/SwapChain.h"
#include "VulkanRenderer/OffScreenTarget.h"
VkFramebuffer ScreenTarget::framebuffer(uint32_t imageIndex)const
{

        return swapChain.getFramebuffer(imageIndex);

}


VkExtent2D ScreenTarget::extent() const { return swapChain.getSwapchainExtent(); }

TargetSignature ScreenTarget::signature() const {
        return { swapChain.getSwapchainImageFormat(), VK_FORMAT_UNDEFINED, VK_SAMPLE_COUNT_1_BIT };
}
