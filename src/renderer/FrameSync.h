/**
 * @file FrameSync.h
 * @brief Sincronización por frame: semáforos, fences y el índice del frame actual.
 */
#ifndef FRAME_SYNC_H
#define FRAME_SYNC_H

#include <vulkan/vulkan.h>
#include <cstdint>
#include <vector>

/**
 * @brief Posee los objetos de sincronización del bucle de render.
 * @details
 * - imageAvailable: uno por frame en vuelo. Se señala cuando la imagen de la swapchain está lista.
 * - inFlightFence:  uno por frame en vuelo. Bloquea la CPU hasta que la GPU termina ese slot. Nace señalado.
 * - renderFinished: uno por IMAGEN de swapchain (la presentación lo retiene hasta readquirir la imagen).
 * @note El VkDevice usado en el constructor debe sobrevivir a este objeto.
 */
class FrameSync {
public:
    /// @brief Número máximo de frames procesándose en paralelo. También es el nº de command buffers.
    static constexpr uint32_t MAX_FRAMES_IN_FLIGHT = 2;
    /**
 * @brief Creates the synchronization primitives needed to coordinate CPU/GPU and GPU/GPU work per frame in flight.
 * @details Creates, per frame in flight:
 * - imageAvailableSemaphore: signaled when the swapchain image is ready to be rendered into.
 * - renderFinishedSemaphore: signaled when rendering has finished, before presenting.
 * - inFlightFence: blocks the CPU from reusing a command buffer still in use by the GPU. Created in the signaled state so the first frame doesn't block indefinitely.
 */
    /**
     * @param device               Dispositivo lógico (préstamo).
     * @param swapChainImageCount  Nº de imágenes de la swapchain (para los semáforos renderFinished).
     * @throws VulkanException si falla la creación; lo ya creado se libera antes de propagar.
     */
    FrameSync(VkDevice device, uint32_t swapChainImageCount);
    ~FrameSync();

    FrameSync(const FrameSync&)            = delete;
    FrameSync& operator=(const FrameSync&) = delete;
    FrameSync(FrameSync&&)                 = delete;
    FrameSync& operator=(FrameSync&&)      = delete;

    /// @brief Espera a que la GPU termine el frame anterior de este slot.
    void waitForFrame() const;
    /// @brief Pone el fence del slot actual a no-señalado. Llamar solo cuando se vaya a enviar trabajo.
    void resetFence() const;

    [[nodiscard]] VkSemaphore imageAvailable() const { return imageAvailableSemaphores[current]; }
    [[nodiscard]] VkFence     inFlightFence()  const { return inFlightFences[current]; }
    [[nodiscard]] VkSemaphore renderFinished(uint32_t imageIndex) const { return renderFinishedSemaphores[imageIndex]; }
    [[nodiscard]] uint32_t    currentFrame()   const noexcept { return current; }

    /// @brief Avanza al siguiente slot (round-robin).
    void nextFrame() noexcept { current = (current + 1) % MAX_FRAMES_IN_FLIGHT; }

    /**
     * @brief Reajusta los semáforos renderFinished si cambió el nº de imágenes de la swapchain.
     * @pre El dispositivo debe estar inactivo (vkDeviceWaitIdle), cosa que ya se hace al recrear la swapchain.
     */
    void onSwapChainRecreated(uint32_t newImageCount);

private:
    void createRenderFinished(uint32_t count);
    void destroyRenderFinished() noexcept;
    void destroyAll() noexcept;

    VkDevice device = VK_NULL_HANDLE; ///< Préstamo (non-owning).
    uint32_t current = 0;

    std::vector<VkSemaphore> imageAvailableSemaphores;
    std::vector<VkSemaphore> renderFinishedSemaphores;
    std::vector<VkFence>     inFlightFences;
};

#endif // FRAME_SYNC_H
