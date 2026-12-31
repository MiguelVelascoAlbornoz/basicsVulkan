//
// Created by Miguel on 31/12/2026.
//

#include "ImGuiLayer.h"

#include <stdexcept>

#include "../common/VulkanInterop.h"

#include "backend/imgui_impl_vulkan.h"
ImGuiLayer::ImGuiLayer(Renderer& renderer) : renderer(renderer)
{
 const VulkanNativeHandles h = VulkanInterop::getHandles(renderer);

 ImGui_ImplVulkan_InitInfo info{};
 info.ApiVersion         = VK_API_VERSION_1_0;   // el mismo que tu VkApplicationInfo
 info.Instance           = h.instance;
 info.PhysicalDevice     = h.physicalDevice;
 info.Device             = h.device;
 info.QueueFamily        = h.graphicsQueueFamily;
 info.Queue              = h.graphicsQueue;
 info.DescriptorPoolSize = 64;                   // el backend crea su propio pool
 info.MinImageCount      = 2;
 info.ImageCount         = h.swapchainImageCount;

 info.PipelineInfoMain.RenderPass  = h.screenRenderPass;
 info.PipelineInfoMain.Subpass     = 0;
 info.PipelineInfoMain.MSAASamples = VK_SAMPLE_COUNT_1_BIT;

 if (!ImGui_ImplVulkan_Init(&info))
  throw std::runtime_error("ImGui_ImplVulkan_Init ha fallado");

 VulkanInterop::setOverlay(renderer, [](VkCommandBuffer cmd) {
     ImGui_ImplVulkan_RenderDrawData(ImGui::GetDrawData(), cmd);
 });
}

 ImGuiLayer::~ImGuiLayer()
{
 vkDeviceWaitIdle(VulkanInterop::getHandles(renderer).device);
 VulkanInterop::setOverlay(renderer, nullptr);
 ImGui_ImplVulkan_Shutdown();
}

 void ImGuiLayer::newFrame()
{
 ImGui_ImplVulkan_NewFrame();
}