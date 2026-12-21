/**
 * @file Renderer.cpp
 * @brief Renderer class implementation.
 * @author Miguel Velasco
 */
#include "VulkanRenderer.h"
#define VK_USE_PLATFORM_WIN32_KHR

#include <windows.h>
#include <imGUI/imgui_impl_sdl3.h>
#include <imGUI/imgui_impl_vulkan.h>


#include "DescriptorPool.h"
#include "FrameSync.h"
#include "../../Registry/Pipelines.h"
#include "../../Registry/Scenes.h"
#include "../../Registry/FrameBuffers.h"
#include "../../Registry/ComputePipelines.h"

#include "VulkanDevice.h"
#include "../Mesh/Mesh.h"
#include "SwapChain.h"
#include "../Pipeline.h"
#include "RenderPass.h"
#include "Surface.h"
#include "VulkanException.h"
#include "../Mesh/FrameBufferObject.h"

#include "../../Registry/Meshes.h"
#include "vulkan/vulkan_win32.h"


class Menu;
/**
 * @brief Initializes the GUI using ImGui with SDL3 and SDL_Renderer3 backends.
 * @details This function sets up the ImGui context, configures the IO settings, If any of the initialization steps fail, it sets the error flag in the Renderer class to true and prints an error message to the standard error stream.
 */
void VulkanRenderer::initGUI(const Window* window)
{
    (void)window;//TODO
    if (!ImGui::CreateContext()) {
        std::cerr << "Error: No se pudo crear el contexto de ImGui in initGUI()." << std::endl;
        return;
    }   

    ImGui::StyleColorsDark();
    //ImGui_ImplSDL3_InitForVulkan(window->window); //TODO
 
    //ImGui_ImplVulkan_InitInfo info = vulkanDevice->getImGuiInfo(imguiDescriptorPool, instance,swapChain->getImageCount());TODO
    //info.PipelineInfoMain.RenderPass   = renderPass;
    //info.PipelineInfoMain.Subpass      = 0;
    //info.PipelineInfoMain.MSAASamples  = VK_SAMPLE_COUNT_1_BIT;

    //if ( !ImGui_ImplVulkan_Init(&info)) {
    //    std::cerr << "Error in initGUI(): ImGui no se inicializó correctamente in initGUI." << std::endl;
    //}
    //#ifdef _DEBUG
    //ImGuiIO& io = ImGui::GetIO();
    //io.IniFilename = nullptr;
    //std::cout << "ImGui version: " << ImGui::GetVersion() << std::endl;
    //std::cout << "Backend Renderer: " << (io.BackendRendererName ? io.BackendRendererName : "null") << std::endl;
    //std::cout << "Backend Platform: " << (io.BackendPlatformName ? io.BackendPlatformName : "null") << std::endl;
    //std::cout << "Display size: " << io.DisplaySize.x << " x " << io.DisplaySize.y << std::endl;
    
    //#endif
}

void VulkanRenderer::initVulkan(void* windowHandle, void* windowInstance)
{
    createVulkanInstance();
    surface = std::make_unique<Surface>(instance,windowHandle, windowInstance);

#ifdef _DEBUG
    std::cout << "(VULKAN) Vulkan surface created successfully.\n";
#endif

    vulkanDevice = std::make_unique<VulkanDevice>(instance,surface->get());

    VkPhysicalDevice physicalDevice = vulkanDevice->getPhysicalDevice();
    VkSurfaceFormatKHR chosenFormat = surface->chooseFormat(physicalDevice);
    renderPass = std::make_unique<RenderPass>(vulkanDevice->getDevice(),chosenFormat.format);
    swapChain = std::make_unique<SwapChain>(vulkanDevice.get(),surface->get(), renderPass->get(), chosenFormat);


    commandBuffers = vulkanDevice->getCommandBuffers(FrameSync::MAX_FRAMES_IN_FLIGHT);

    frameSync = std::make_unique<FrameSync>(vulkanDevice->getDevice(),swapChain->getImageCount());

    descriptorPool =std::make_unique<DescriptorPool>(
    vulkanDevice->getDevice(),
    std::vector<VkDescriptorPoolSize>{
        { VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,         4 },
        { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 5 } },
    5 );

}



VulkanRenderer::VulkanRenderer(void* windowHandle, void* windowInstance)
{
    initVulkan(windowHandle,windowInstance);
    //initGUI(window);

}

VulkanRenderer::~VulkanRenderer()
{
    const VkDevice device = vulkanDevice->getDevice();
    vkDeviceWaitIdle(device);
    //ImGui
    ImGui_ImplVulkan_Shutdown();
    ImGui_ImplSDL3_Shutdown();
    ImGui::DestroyContext();

    FrameBuffers::freeFrameBuffers();
   

    Pipelines::freePipelines();
    ComputePipelines::freePipelines();



    // 14. Instancia (lo último, siempre)
    if (instance != VK_NULL_HANDLE) {
        vkDestroyInstance(instance, nullptr);
    }
}


void VulkanRenderer::recordCommandBuffer(VkCommandBuffer commandBuffer, uint32_t imageIndex) {
    VkCommandBufferBeginInfo beginInfo{};
    beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;

    VK_CHECK (vkBeginCommandBuffer(commandBuffer, &beginInfo));

    // ---- PASADA 1: escena -> FBO ----

    for (const auto& fbo : FrameBuffers::activeFBOs)
    {
        fbo->beginRenderPass(commandBuffer);
        fbo->renderScenes(commandBuffer);
        fbo->endRenderPass(commandBuffer);
    }


    // ---- PASADA 2: FBO -> swapchain (post-proceso) ----
    VkExtent2D swapchainExtent = swapChain->getSwapchainExtent();
    VkClearValue clearColor = { {{0.0f, 0.0f, 0.0f, 1.0f}} };
    VkRenderPassBeginInfo renderPassInfo{};
    renderPassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
    renderPassInfo.renderPass  = renderPass->get();
    renderPassInfo.framebuffer = swapChain->getFramebuffer(imageIndex);
    renderPassInfo.renderArea.extent = swapChain->getSwapchainExtent();
    renderPassInfo.clearValueCount = 1;
    renderPassInfo.pClearValues = &clearColor;


    vkCmdBeginRenderPass(commandBuffer, &renderPassInfo, VK_SUBPASS_CONTENTS_INLINE);



    // Viewport y scissor son dinámicos en el pipeline, hay que setearlos cada frame
    VkViewport viewport;
    viewport.x        = 0.0f;
    viewport.y        = 0.0f;
    viewport.width    = static_cast<float>(swapchainExtent.width);
    viewport.height   = static_cast<float>(swapchainExtent.height);
    viewport.minDepth = 0.0f;
    viewport.maxDepth = 1.0f;
    vkCmdSetViewport(commandBuffer, 0, 1, &viewport);

    VkRect2D scissor{};
    scissor.offset = {.x = 0, .y = 0};
    scissor.extent = swapchainExtent;
    vkCmdSetScissor(commandBuffer, 0, 1, &scissor);

    Pipeline* quadPipeline = FrameBuffers::defaultFrameBuffer->getMultiSamplerPower() > 0 ?Pipelines::getPipeline(POST_PROCESS_PIPELINE_MSAA_ID) : Pipelines::getPipeline(POST_PROCESS_PIPELINE_ID);
    quadPipeline->bind(commandBuffer);
    vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
    quadPipeline->getPipelineLayout(), 0, 1, &quadPipeline->descriptorSet, 0, nullptr);
    Meshes::quadMesh->bind(commandBuffer);
    Meshes::quadMesh->draw(commandBuffer);

    //scene->render(commandBuffer); // Renderizar la escena (dibujar los meshes)

    //ImGui_ImplVulkan_RenderDrawData(ImGui::GetDrawData(), commandBuffer);TODO

    vkCmdEndRenderPass(commandBuffer);

    VK_CHECK (vkEndCommandBuffer(commandBuffer));

}

void VulkanRenderer::update()
{

    const uint32_t frame = frameSync->currentFrame();

   // 1. Esperar a que el frame anterior en este slot termine de usarse
    frameSync->waitForFrame();
    // 2. Adquirir la siguiente imagen disponible de la swapchain

    auto imageIndex = swapChain->acquireNextImage(frameSync->imageAvailable());
    if (!imageIndex) {
        recreateSwapChain();   // ya existe en Renderer; vuelve a crear también lo que dependa del tamaño
        return;                // salta este frame; el fence aún no se ha reseteado, así que no hay deadlock
    }


    // 3. Resetear el fence solo ahora que sabemos que vamos a enviar trabajo
    frameSync->resetFence();
    // 4. Grabar el command buffer de este frame
    VK_CHECK(vkResetCommandBuffer(commandBuffers[frame], 0));
    recordCommandBuffer(commandBuffers[frame], imageIndex.value());

    // 5. Enviar el command buffer a la cola de graphics

    VkSemaphore          waitSemaphore   = frameSync->imageAvailable();
    VkSemaphore          signalSemaphore = frameSync->renderFinished(*imageIndex);
    VkPipelineStageFlags waitStage       = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;

    VkSubmitInfo submitInfo{};
    submitInfo.sType                = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    submitInfo.waitSemaphoreCount   = 1;
    submitInfo.pWaitSemaphores      = &waitSemaphore;
    submitInfo.pWaitDstStageMask    = &waitStage;
    submitInfo.commandBufferCount   = 1;
    submitInfo.pCommandBuffers      = &commandBuffers[frame];
    submitInfo.signalSemaphoreCount = 1;
    submitInfo.pSignalSemaphores    = &signalSemaphore;

    (vulkanDevice->queueSubmit(&submitInfo, frameSync->inFlightFence()));

    // 6. Presentar la imagen ya renderizada
    if (!swapChain->presentImage(*imageIndex, signalSemaphore)) {
        recreateSwapChain();
    }

    frameSync->nextFrame();
}

VkDescriptorPool VulkanRenderer::getDescriptorPool()
{
    return descriptorPool->get();
}
VkRenderPass VulkanRenderer::getRenderPass()
{
    return renderPass->get();
}


