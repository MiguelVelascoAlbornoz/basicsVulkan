#include "FrameSync.h"
#include "VulkanException.h"

FrameSync::FrameSync(VkDevice device, uint32_t swapChainImageCount)
    : device(device)
{
    // Si el constructor lanza, el destructor NO se ejecuta: hay que limpiar a mano lo ya creado.
    try {
        imageAvailableSemaphores.assign(MAX_FRAMES_IN_FLIGHT, VK_NULL_HANDLE);
        inFlightFences.assign(MAX_FRAMES_IN_FLIGHT, VK_NULL_HANDLE);

        VkSemaphoreCreateInfo semaphoreInfo{};
        semaphoreInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

        VkFenceCreateInfo fenceInfo{};
        fenceInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
        fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT; // el primer frame no se bloquea

        for (uint32_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
            VK_CHECK(vkCreateSemaphore(device, &semaphoreInfo, nullptr, &imageAvailableSemaphores[i]));
            VK_CHECK(vkCreateFence(device, &fenceInfo, nullptr, &inFlightFences[i]));
        }
        createRenderFinished(swapChainImageCount);
    } catch (...) {
        destroyAll();
        throw;
    }
}

FrameSync::~FrameSync()
{
    destroyAll();
}

void FrameSync::waitForFrame() const
{
    VK_CHECK(vkWaitForFences(device, 1, &inFlightFences[current], VK_TRUE, UINT64_MAX));
}

void FrameSync::resetFence() const
{
    VK_CHECK(vkResetFences(device, 1, &inFlightFences[current]));
}

void FrameSync::onSwapChainRecreated(uint32_t newImageCount)
{
    destroyRenderFinished();
    createRenderFinished(newImageCount);
}

void FrameSync::createRenderFinished(uint32_t count)
{
    VkSemaphoreCreateInfo semaphoreInfo{};
    semaphoreInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

    renderFinishedSemaphores.assign(count, VK_NULL_HANDLE);
    for (uint32_t i = 0; i < count; i++) {
        VK_CHECK(vkCreateSemaphore(device, &semaphoreInfo, nullptr, &renderFinishedSemaphores[i]));
    }
}

void FrameSync::destroyRenderFinished() noexcept
{
    for (VkSemaphore s : renderFinishedSemaphores) {
        if (s != VK_NULL_HANDLE) vkDestroySemaphore(device, s, nullptr);
    }
    renderFinishedSemaphores.clear();
}

void FrameSync::destroyAll() noexcept
{
    for (VkSemaphore s : imageAvailableSemaphores) {
        if (s != VK_NULL_HANDLE) vkDestroySemaphore(device, s, nullptr);
    }
    for (VkFence f : inFlightFences) {
        if (f != VK_NULL_HANDLE) vkDestroyFence(device, f, nullptr);
    }
    imageAvailableSemaphores.clear();
    inFlightFences.clear();
    destroyRenderFinished();
}
