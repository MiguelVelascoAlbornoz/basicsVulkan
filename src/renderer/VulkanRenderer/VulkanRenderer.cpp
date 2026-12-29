/**
 * @file Renderer.cpp
 * @brief Renderer class implementation.
 * @author Miguel Velasco
 */
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include "VulkanRenderer.h"
#define VK_USE_PLATFORM_WIN32_KHR

#include <iostream>
#include <span>
#include <thread>
#include <windows.h>
//#include <imGUI/imgui_impl_sdl3.h>
//#include <imGUI/imgui_impl_vulkan.h>


#include "DescriptorPool.h"
#include "FrameSync.h"
#include "GraphicsPipeline.h"


#include "VulkanDevice.h"
#include "../Mesh/Mesh.h"
#include "../RenderTarget.h"
#include "../Shader/Shader.h"
#include "SwapChain.h"
#include "RenderPass.h"
#include "ResourceSet.h"
#include "Surface.h"
#include "SurfaceUnavailableException.h"
#include "VulkanException.h"
#include "vulkan/vulkan_win32.h"
#include "../common/RendererException.h"
class Menu;

/**
 * @brief Initializes the GUI using ImGui with SDL3 and SDL_Renderer3 backends.
 * @details This function sets up the ImGui context, configures the IO settings, If any of the initialization steps fail, it sets the error flag in the Renderer class to true and prints an error message to the standard error stream.
 */
/*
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
}*/

// Crea los objetos Vulkan en orden de dependencia.
// El descriptor pool limita cuántos shaders con recursos caben.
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
    std::vector<VkDescriptorPoolSize>{{ VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,         200 },
{ VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 5 } },
        100 );

    swapchainTarget = std::make_unique<ScreenTarget>(*swapChain,renderPass->get());

}


// Espera a que la GPU quede libre.
void VulkanRenderer::waitIdle()
{
    vkDeviceWaitIdle(vulkanDevice->getDevice());
}



VulkanRenderer::VulkanRenderer(void* windowHandle, void* windowInstance)
{
    initVulkan(windowHandle,windowInstance);
    //initGUI(window);
}

// Espera a la GPU y libera ImGui y la instancia; los demás miembros
// se destruyen después, al salir del destructor.
VulkanRenderer::~VulkanRenderer()
{


    //ImGui
    //ImGui_ImplVulkan_Shutdown();
    //ImGui_ImplSDL3_Shutdown();
    //ImGui::DestroyContext();

    vkDeviceWaitIdle(vulkanDevice->getDevice());

    swapchainTarget.reset();
    descriptorPool.reset();
    frameSync.reset();
    swapChain.reset();
    renderPass.reset();
    vulkanDevice.reset();
    surface.reset();

    // 14. Instancia (lo último, siempre)
    if (instance != VK_NULL_HANDLE) {
        vkDestroyInstance(instance, nullptr);
    }
}



/**
 * @brief Graba los comandos de un frame, un render pass por cada PassData y en su orden.
 *
 * @param cmd        Command buffer ya reseteado y que la GPU no esté usando.
 * @param imageIndex Imagen adquirida de la swapchain.
 * @param passes     Pasadas con sus pedidos ya resueltos. No se transfiere la propiedad.
 */
void VulkanRenderer::recordCommandBuffer(const VkCommandBuffer cmd, const uint32_t imageIndex,
                                         std::span<const PassData> passes)
{
    VkCommandBufferBeginInfo begin {};
    begin.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    VK_CHECK(vkBeginCommandBuffer(cmd, &begin));

    for (const PassData& pass : passes)
    {
        const RenderTarget& target =
            pass.target == nullptr ? static_cast<const RenderTarget&>(*swapchainTarget) : *pass.target;
        target.begin(cmd,imageIndex);

        const GraphicsPipeline* bound = nullptr;
        for (const DrawItem& d : pass.draws){
            GraphicsPipeline* pipeline = d.shader->getPipeline(target.renderPass(), target.signature());
            if (pipeline != bound)
            {
                for (uint32_t i = 0; i < d.sets.size(); ++i){
                    pipeline->bindSet(cmd, i, d.sets[i]->get());
                }
                pipeline->bind(cmd);

                bound = pipeline;
            }
                if (d.pushDataSize > 0){
                    if (d.shader->getPushConstantSize()  != d.pushDataSize) throw std::runtime_error("recordCommandBuffer(): invalid push constant size.");
                    pipeline->pushConstants(cmd,d.pushData,d.pushDataSize);
                }
                d.mesh->bind(cmd);
                d.mesh->draw(cmd);

        }
        target.end(cmd);
    }

    VK_CHECK(vkEndCommandBuffer(cmd));
}


/**
 * @brief Graba, envía y presenta un frame.
 *
 * Si la swapchain está desactualizada, la recrea y se salta el frame.
 * @param passes Pasadas a grabar, en orden.
 */
void VulkanRenderer::render(const std::span<const PassData> passes)
{
    const uint32_t frame = frameSync->currentFrame();
    frameSync->waitForFrame();

    const auto imageIndex = swapChain->acquireNextImage(frameSync->imageAvailable());
    try
    {
        if (!imageIndex) {

            recreateSwapChain();
            return;
        }


        VK_CHECK(vkResetCommandBuffer(commandBuffers[frame], 0));
        recordCommandBuffer(commandBuffers[frame], *imageIndex, passes);

        // 5. Enviar el command buffer a la cola de graphics

        const VkSemaphore          waitSemaphore   = frameSync->imageAvailable();
        const VkSemaphore          signalSemaphore = frameSync->renderFinished(*imageIndex);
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
        frameSync->resetFence();
        (vulkanDevice->queueSubmit(&submitInfo, frameSync->inFlightFence()));

        // 6. Presentar la imagen ya renderizada
        if (!swapChain->presentImage(*imageIndex, signalSemaphore)) {
            recreateSwapChain();
        }
    }catch (const FatalError& ) {
        throw;
    } catch (const std::exception& e) {
        throw FatalError(e.what());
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

// Instancia con las extensiones Win32; en _DEBUG activa la validación.
void VulkanRenderer::createVulkanInstance()
{
    /**
     * Create Vulkan instance
     */
    // Extensions necesarias para SDL3
    uint32_t layerCount;
    vkEnumerateInstanceLayerProperties(&layerCount, nullptr);

    std::vector<VkLayerProperties> layers(layerCount);
    vkEnumerateInstanceLayerProperties(&layerCount, layers.data());
    std::string layerName;
    std::vector<const char*> validationLayers;
#ifdef _DEBUG
    for (const auto& layer : layers) {
        std::cout << "(VULKAN) Available layer: " << layer.layerName << std::endl;
        if (layer.layerName == std::string("VK_LAYER_KHRONOS_validation")) {
            validationLayers.push_back(layer.layerName);
        }
    }
#endif

    std::vector<const char*> extensions = {
        VK_KHR_SURFACE_EXTENSION_NAME,
        VK_KHR_WIN32_SURFACE_EXTENSION_NAME
    };

#ifdef _DEBUG
    std::cout << "(VULKAN) Extensions:" << std::endl;
    for (const char* ext : extensions) {
        std::cout << " - " << ext << std::endl;
    }
#endif

    VkApplicationInfo appInfo{};
    appInfo.sType      = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    appInfo.pApplicationName   = PROJECT_NAME;
    //appInfo.applicationVersion = VK_MAKE_VERSION(1, 0, 0);
    appInfo.pEngineName        = "BasicsVulkan";
    appInfo.engineVersion      = VK_MAKE_VERSION(1, 0, 0);
    appInfo.apiVersion         = VK_API_VERSION_1_0;

    VkInstanceCreateInfo createInfo{};
    createInfo.sType                   = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    createInfo.pApplicationInfo        = &appInfo;
    createInfo.enabledExtensionCount   = extensions.size();
    createInfo.ppEnabledExtensionNames = extensions.data();
    createInfo.enabledLayerCount =
        static_cast<uint32_t>(validationLayers.size());

    createInfo.ppEnabledLayerNames =
        validationLayers.data();


    VK_CHECK(vkCreateInstance(&createInfo, nullptr, &instance));

#ifdef _DEBUG
        std::cout << "(VULKAN) Vulkan está disponible!\n";
#endif

}

// Espera a la GPU y rehace swapchain y semáforos.
void VulkanRenderer::recreateSwapChain()
{
    VK_CHECK(vkDeviceWaitIdle(vulkanDevice->getDevice())); // Esperar a que el dispositivo esté inactivo antes de recrear el swapchain
    //Assim quando falha por que a janela esta minimizada el renderer solo hace skip frame basicamente
    try
    {
        swapChain->recreateSwapChain(renderPass->get(),surface->get());
    } catch (SurfaceUnavailableException& e) {return; }
    frameSync->onSwapChainRecreated(swapChain->getImageCount());
}
void VulkanRenderer::waitForFrame() { frameSync->waitForFrame(); }
uint32_t VulkanRenderer::currentFrame() const { return frameSync->currentFrame(); }

int VulkanRenderer::getScreenWidth() const
{
    return swapChain->getSwapchainWidth();
}
int VulkanRenderer::getScreenHeight() const
{
    return swapChain->getSwapchainHeight();
}