/**
 * @file RenderPass.h
 * @brief Wrapper RAII de VkRenderPass para el pase final que escribe en la swapchain.
 */
#ifndef RENDER_PASS_H
#define RENDER_PASS_H

#include <vulkan/vulkan.h>

/**
 * @brief Render pass con un único color attachment (imagen de la swapchain) y una subpass.
 * @details Describe: formato del attachment, load/store ops, layouts (UNDEFINED -> PRESENT_SRC_KHR)
 * y la dependencia de entrada que sincroniza con la adquisición de la imagen.
 * @note El VkDevice usado en el constructor debe sobrevivir a este RenderPass.

* @brief Creates the render pass, which describes the attachments (color, depth, etc.) used during rendering and how they are handled across subpasses.
*
* @details Defines:
* 1. A color attachment description (format taken from swapchainFormat, load/store ops, initial/final layout).
* 2. A single subpass that references the color attachment.
* 3. A subpass dependency to synchronize the implicit layout transition with the swapchain image acquisition.
* The resulting VkRenderPass is required by createFramebuffers() and createPipeline().
*/
class RenderPass {
public:
    /**
     * @param device       Dispositivo lógico (préstamo, no se destruye aquí).
     * @param colorFormat  Formato de las imágenes de la swapchain.
     * @throws VulkanException si falla la creación.
     */
    RenderPass(VkDevice device, VkFormat colorFormat);
    ~RenderPass();

    RenderPass(const RenderPass&)            = delete;
    RenderPass& operator=(const RenderPass&) = delete;
    RenderPass(RenderPass&&)                 = delete;
    RenderPass& operator=(RenderPass&&)      = delete;

    [[nodiscard]] VkRenderPass get()    const noexcept { return renderPass; }
    [[nodiscard]] VkFormat getFormat()  const noexcept { return colorFormat; }

private:
    VkDevice     device     = VK_NULL_HANDLE; ///< Préstamo (non-owning).
    VkFormat     colorFormat = VK_FORMAT_UNDEFINED;
    /// @brief Render pass, describe los attachments y su manejo a lo largo de las subpasses.
    /** @note RenderPass define:
     *
    - Cuántos attachments hay (color, depth, etc.)

    - Sus formatos

    - Cómo se cargan/guardan

    - Los subpasses
     */
    VkRenderPass renderPass = VK_NULL_HANDLE;
};

#endif // RENDER_PASS_H
