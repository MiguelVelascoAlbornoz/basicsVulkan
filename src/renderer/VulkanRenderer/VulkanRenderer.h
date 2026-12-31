/**
 * @file Renderer.h
 * @brief Renderer class declaration and all his features.
 * @author Miguel Velasco
 */

#ifndef RENDERER_H
#define RENDERER_H
#include <functional>
#include <memory>
#include <span>

#include <vector>
#include <vulkan/vulkan.h>

#include "SwapChain.h"
class ResourceSet;
class ScreenTarget;
class Mesh;
class Shader;
class RenderPass;
class DescriptorPool;
class VulkanDevice;
class FrameSync;
class VulkanRenderer;
class Surface;
struct SDL_Renderer;
class SwapChain;
class Window;
class FrameBufferObject;
class ResourceSet;
class RenderTarget;

/** @brief Un dibujo ya traducido a objetos. No posee nada. */
struct DrawItem {
    Shader* shader;       // no const: getPipeline() rellena su caché
    const Mesh* mesh;
    const void* pushData;
    size_t pushDataSize;
    std::vector<const ResourceSet*> sets;
};

/**
 * @brief Un render pass: destino y lo que se dibuja en él.
 * target == nullptr significa la pantalla (swapchain).
 */
struct PassData {
    const RenderTarget* target;
    std::vector<DrawItem> draws;
};
/**
 * @brief The Renderer class encapsulates the creation and management of an SDL renderer, including error management and GUI initialization.
 * It provides methods to initialize the renderer, manage errors, and set up the GUI.
 */
class VulkanRenderer
{
public:
    // Uso: lo crea y lo llama Renderer; la app no debería usarlo directamente.
    // Por frame se llama a render() con las pasadas ya preparadas.
    void waitForFrame();
    uint32_t currentFrame() const;
    /** @brief Bloquea hasta que la GPU termine. Usar antes de destruir recursos. */
    void waitIdle();
    VkInstance getInstance() {return instance;}
    uint32_t getSwapchainImageCount() {return swapChain->getImageCount();};
    /**
     * @brief Constructor of the Renderer class.
     * @details Initializes the SDL renderer for the given window and ImGUI. If the renderer fails to initialize, it sets the error flag to true and prints an error message to the standard error stream.
     */
    explicit VulkanRenderer(void* windowHandle, void* windowInstance);
    // Pool y render pass de pantalla, necesarios para crear shaders y pipelines.
    VkDescriptorPool getDescriptorPool();
    VkRenderPass getRenderPass();
    /**
     * @brief Destructor of the Renderer class.
     * @details Destroys the SDL renderer to clean up resources when the Renderer object is destroyed.
     */
    ~VulkanRenderer();
    [[nodiscard]] VulkanDevice* getVulkanDevice() const { return vulkanDevice.get(); } /**< @brief Get the Vulkan device used by the renderer. */

    /** @brief Graba, envía y presenta un frame. Las pasadas se graban en orden. */
    void render(std::span<const PassData> passes);
    /** @brief Rehace la swapchain (p. ej. al cambiar el tamaño de la ventana). */
    void recreateSwapChain();
    /** @brief Destino de pantalla. El puntero sigue siendo propiedad de esta clase. */
    ScreenTarget* getScreenTarget() const { return swapchainTarget.get(); };
    int getScreenWidth() const;
    int getScreenHeight() const;
    std::function<void(VkCommandBuffer)> overlay;
private:
    friend class ImGuiLayer;

    std::unique_ptr<ScreenTarget> swapchainTarget;
    // Solo graba comandos; la GPU los ejecuta tras el submit.
    void recordCommandBuffer(VkCommandBuffer cmd, uint32_t imageIndex, std::span<const PassData> passes);

    void initGUI(const Window *window);

    /**< @brief Initializes Vulkan for rendering.
 * @details This method sets up the Vulkan instance, surface, physical device, logical device, swapchain, render pass, and pipeline. If any of the initialization steps fail, it sets the error flag to true and prints an error message to the standard error stream.
 */
    void initVulkan(void* windowHandle, void* windowInstance);
    /**
     * @brief Initializes the Vulkan instance, which is the entry point to the Vulkan API.
     * @details This method creates a Vulkan instance with the required extensions and validation layers. If the instance creation fails, it sets the error flag to true and prints an error message to the standard error stream.
     * @return true if the Vulkan instance was created successfully, false otherwise.
     */
    void createVulkanInstance();

    // ==================== Pipeline gráfico ====================
    std::unique_ptr<Surface>        surface;
    std::unique_ptr<VulkanDevice>   vulkanDevice;
    std::unique_ptr<RenderPass>     renderPass;
    std::unique_ptr<SwapChain>      swapChain;      // después del renderPass: sus framebuffers lo usan
    std::unique_ptr<FrameSync>      frameSync;
    std::unique_ptr<DescriptorPool> descriptorPool;

    VkInstance instance = VK_NULL_HANDLE;
    // ==================== Comandos ====================


    /// @brief Command buffers de dibujo, uno por cada frame en vuelo (ver MAX_FRAMES_IN_FLIGHT).
    std::vector<VkCommandBuffer> commandBuffers;
};

#endif