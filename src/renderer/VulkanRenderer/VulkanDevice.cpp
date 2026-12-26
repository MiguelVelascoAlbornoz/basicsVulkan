#include "VulkanDevice.h"

#include <iostream>
#include <thread>
#include <filesystem>
#include <string>

#include "ShaderCompileException.h"
#include "windows.h"
#include "VulkanException.h"


VulkanDevice::VulkanDevice(VkInstance instance, VkSurfaceKHR surface)
{
    pickPhysicalDevice(instance);
    createLogicalDevice(surface);
    try
    {
        createCommandPool();
    } catch (...)
    {
        if (device != VK_NULL_HANDLE) {
            vkDestroyDevice(device, nullptr);
            throw;
        }
    }

}

VulkanDevice::~VulkanDevice()
{    // 4. Command pool (destruye automáticamente los command buffers alocados de él)
    if (commandPool != VK_NULL_HANDLE) {
        vkDestroyCommandPool(device, commandPool, nullptr);
    }
    // 12. Device (después de TODO lo que dependía de él)
    if (device != VK_NULL_HANDLE) {
     vkDestroyDevice(device, nullptr);
    }
}
// Agregar a VulkanDevice
void VulkanDevice::copyBufferToImage(VkBuffer buffer, VkImage image, uint32_t width, uint32_t height) {
    VkCommandBuffer cmd = beginSingleTimeCommands();
    VkBufferImageCopy region{};
    region.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    region.imageSubresource.layerCount = 1;
    region.imageExtent = { width, height, 1 };
    vkCmdCopyBufferToImage(cmd, buffer, image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region);
    endSingleTimeCommands(cmd);
}
    /*ImGui_ImplVulkan_InitInfo VulkanDevice::getImGuiInfo(VkDescriptorPool& imguiDescriptorPool, VkInstance instance, int imageCount) const {
    // Descriptor pool dedicado para ImGui
    VkDescriptorPoolSize poolSizes[] = { { .type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .descriptorCount = 100 } };
    VkDescriptorPoolCreateInfo poolInfo{};
    poolInfo.sType         = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    poolInfo.flags         = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT;
    poolInfo.maxSets       = 100;
    poolInfo.poolSizeCount = 1;
    poolInfo.pPoolSizes    = poolSizes;
    vkCreateDescriptorPool(device, &poolInfo, nullptr, &imguiDescriptorPool);

    ImGui_ImplVulkan_InitInfo info = {};
    info.Instance            = instance;
    info.PhysicalDevice      = physicalDevice;
    info.Device              = device;
    info.QueueFamily         = graphicsQueueFamilyIndex;
    info.Queue               = graphicsQueue;
    info.DescriptorPool      = imguiDescriptorPool;
    info.MinImageCount       = 2;
    info.ImageCount          = imageCount;
    info.Allocator           = nullptr;
    info.CheckVkResultFn     = nullptr;*/

    //return info;

//}

void VulkanDevice::pickPhysicalDevice(VkInstance instance)
{

    // Implementación de selección de dispositivo físico
    /**1. Enumeration of available GPUs in the system */
    uint32_t deviceCount = 0;
    VK_CHECK(vkEnumeratePhysicalDevices(instance, &deviceCount, nullptr));

    std::vector<VkPhysicalDevice> devices(deviceCount);
    VK_CHECK(vkEnumeratePhysicalDevices(instance, &deviceCount, devices.data()));

    #ifdef _DEBUG
    std::cout << "(VULKAN) Available physical devices:" << std::endl;
    for (const auto& device : devices) {
        VkPhysicalDeviceProperties deviceProperties;
        vkGetPhysicalDeviceProperties(device, &deviceProperties);
        std::cout << " - " << deviceProperties.deviceName << std::endl;
    }
    #endif

    /**
     *2. Select one GPU device:
     @note this system has a dedicated GPU and an integrated GPU, we prefer the dedicated one.
     */
    for (const auto& device : devices) {
        VkPhysicalDeviceProperties props;
        vkGetPhysicalDeviceProperties(device, &props);

        // Preferir GPU dedicada sobre integrada
        if (props.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU) {
          physicalDevice = device;
          break;
        }
    }
    //No se encontró una GPU dedicada, seleccionar la primera disponible
    if (physicalDevice == VK_NULL_HANDLE) {
        if (!devices.empty()) {
            physicalDevice = devices[0];
        } else {
            throw VulkanException("No fueron encontrados dispositivos fisicos compatibles con vulkan.",__FILE__,__LINE__);
        }
    }
    #ifdef _DEBUG
    VkPhysicalDeviceProperties selectedProps{};
    vkGetPhysicalDeviceProperties(physicalDevice, &selectedProps);
    std::cout << "(VULKAN) Selected physical device: " << selectedProps.deviceName << std::endl;
    std::cout << "(VULKAN) Device type: " << (selectedProps.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU ? "Discrete GPU" : "Integrated GPU") << std::endl;
    std::cout << "(VULKAN) API version: " << VK_VERSION_MAJOR(selectedProps.apiVersion) << "." << VK_VERSION_MINOR(selectedProps.apiVersion) << "." << VK_VERSION_PATCH(selectedProps.apiVersion) << std::endl;
    std::cout << "(VULKAN) Driver version: " << selectedProps.driverVersion << std::endl;
    std::cout << "(VULKAN) Vendor ID: " << selectedProps.vendorID << std::endl;
    std::cout << "(VULKAN) Device ID: " << selectedProps.deviceID << std::endl;
    std::cout << "(VULKAN) Max image dimension 2D: " << selectedProps.limits.maxImageDimension2D << std::endl;
    std::cout << "(VULKAN) Max uniform buffer range: " << selectedProps.limits.maxUniformBufferRange << std::endl;
    std::cout << "(VULKAN) Max storage buffer range: " << selectedProps.limits.maxStorageBufferRange << std::endl;
    std::cout << "(VULKAN) Max push constants size: " << selectedProps.limits.maxPushConstantsSize << std::endl;
    std::cout << "(VULKAN) Max memory allocation count: " << selectedProps.limits.maxMemoryAllocationCount << std::endl;
    std::cout << "(VULKAN) Max sampler allocation count: " << selectedProps.limits.maxSamplerAllocationCount << std::endl;
    
    #endif
}
void VulkanDevice::createLogicalDevice(VkSurfaceKHR surface)
{
    uint32_t graphicsFamily = -1;
    uint32_t presentFamily = -1;
    /**
     * Get the queu family of the selected physical device
     */
    uint32_t queueFamilyCount = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(physicalDevice, &queueFamilyCount, nullptr);

    std::vector<VkQueueFamilyProperties> families(queueFamilyCount);
    vkGetPhysicalDeviceQueueFamilyProperties(physicalDevice, &queueFamilyCount, families.data());


    for (uint32_t i = 0; i < families.size(); i++) {
        // Verificar graphics
        if (families[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) {
            graphicsFamily = i;
        }

        // Verificar present para este mismo índice
        VkBool32 presentSupport = false;
        vkGetPhysicalDeviceSurfaceSupportKHR(physicalDevice, i, surface, &presentSupport);
        if (presentSupport) {
            presentFamily = i;
        }

        // Si ya tenemos ambos, salir
        if (graphicsFamily != 0xFFFFFFFF && presentFamily != 0xFFFFFFFF) break;
    }

    // Ahora sí verificar errores
    if (graphicsFamily == 0xFFFFFFFF) {
        throw VulkanException("No se encontro familia de colas con soporte de graficos.",__FILE__,__LINE__);
    }
    if (presentFamily == 0xFFFFFFFF) {
        throw VulkanException("No se encontro familia de colas con soporte de presentacion.",__FILE__,__LINE__);
    }
    if (presentFamily != graphicsFamily) {
        throw VulkanException("La familia de colas de graficos y de presentacion no coinciden.",__FILE__,__LINE__);

    }
    
    float queuePriority = 1.0f;
    VkDeviceQueueCreateInfo queueCreateInfo{};
    queueCreateInfo.sType            = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
    queueCreateInfo.queueFamilyIndex = graphicsFamily; // índice obtenido en pickPhysicalDevice
    queueCreateInfo.queueCount       = 1;
    queueCreateInfo.pQueuePriorities = &queuePriority;
    
    const std::vector<const char*> deviceExtensions = {
        VK_KHR_SWAPCHAIN_EXTENSION_NAME
        };
    VkPhysicalDeviceFeatures deviceFeatures{}; // <-- nuevo
    deviceFeatures.sampleRateShading = VK_TRUE; // <-- nuevo, necesario para sampleShadingEnable

    VkDeviceCreateInfo createInfo{};
    createInfo.sType                   = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    createInfo.queueCreateInfoCount    = queueCreateInfo.queueCount;
    createInfo.pQueueCreateInfos       = &queueCreateInfo;
    createInfo.enabledExtensionCount   = deviceExtensions.size();
    createInfo.ppEnabledExtensionNames = deviceExtensions.data();
    createInfo.pEnabledFeatures        = &deviceFeatures;



    // <-- nuevo

    VK_CHECK(vkCreateDevice(physicalDevice, &createInfo, nullptr, &device));

#ifdef _DEBUG
    std::cout << "(VULKAN) Dispositivo lógico creado correctamente." << std::endl;
#endif

    vkGetDeviceQueue(device, graphicsFamily, 0, &graphicsQueue);
    vkGetDeviceQueue(device, presentFamily,  0, &presentQueue);

    // Guardar índices para el swapchain después
    this->graphicsQueueFamilyIndex = graphicsFamily;
    this->presentQueueFamilyIndex  = presentFamily;
}

void VulkanDevice::queueSubmit(const VkSubmitInfo *submitInfo, VkFence fence)
{
    VK_CHECK( vkQueueSubmit(graphicsQueue, 1, submitInfo, fence));
}

VkResult VulkanDevice::presentKHR(VkPresentInfoKHR *presentInfo)
{
    return (vkQueuePresentKHR(presentQueue, presentInfo));
}
void VulkanDevice::createCommandPool()
{
    VkCommandPoolCreateInfo poolInfo{};
    poolInfo.sType            = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    poolInfo.flags            = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    poolInfo.queueFamilyIndex = graphicsQueueFamilyIndex; // el índice que guardaste al elegir el physical device
    VK_CHECK(vkCreateCommandPool(device, &poolInfo, nullptr, &commandPool));
    #ifdef _DEBUG
    std::cout << "(VULKAN) Command pool creado correctamente." << std::endl;
    #endif
}
std::vector<VkCommandBuffer> VulkanDevice::getCommandBuffers(uint32_t count)
{
    std::vector<VkCommandBuffer> commandBuffers(count);

    VkCommandBufferAllocateInfo allocInfo{};
    allocInfo.sType              = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    allocInfo.commandPool        = commandPool;
    allocInfo.level              = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    allocInfo.commandBufferCount = count;

    VK_CHECK (vkAllocateCommandBuffers(device, &allocInfo, commandBuffers.data()));

    #ifdef _DEBUG
    std::cout << "(VULKAN) " << commandBuffers.size() << " command buffers creados correctamente." << std::endl;
    #endif
    return commandBuffers;
}
// VulkanDevice.cpp

void VulkanDevice::createBuffer(VkDeviceSize size, VkBufferUsageFlags usage,
                                  VkMemoryPropertyFlags properties,
                                  VkBuffer& buffer, VkDeviceMemory& bufferMemory)
{
    // 1. Crear el VkBuffer (esto solo describe el buffer, no reserva memoria todavía)
    VkBufferCreateInfo bufferInfo{};
    bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    bufferInfo.size = size;
    bufferInfo.usage = usage;
    bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

    VK_CHECK(vkCreateBuffer(device, &bufferInfo, nullptr, &buffer) ) ;

    // 2. Preguntar qué memoria necesita ese buffer (tamaño real, alineación, tipos compatibles)
    VkMemoryRequirements memRequirements;
    vkGetBufferMemoryRequirements(device, buffer, &memRequirements);

    // 3. Alocar la memoria del tipo correcto (host visible, device local, etc)
    VkMemoryAllocateInfo allocInfo{};
    allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    allocInfo.allocationSize = memRequirements.size;
    allocInfo.memoryTypeIndex = findMemoryType(memRequirements.memoryTypeBits, properties);

    VK_CHECK(vkAllocateMemory(device, &allocInfo, nullptr, &bufferMemory));

    // 4. Asociar la memoria alocada con el buffer creado
    VK_CHECK(vkBindBufferMemory(device, buffer, bufferMemory, 0));
}
uint32_t VulkanDevice::findMemoryType(uint32_t typeFilter, VkMemoryPropertyFlags properties)
{


    VkPhysicalDeviceMemoryProperties memProperties;
    vkGetPhysicalDeviceMemoryProperties(physicalDevice, &memProperties);

    for (uint32_t i = 0; i < memProperties.memoryTypeCount; i++) {
        const bool isSupported = typeFilter & (1 << i);
        bool hasProperties = (memProperties.memoryTypes[i].propertyFlags & properties) == properties;

        if (isSupported && hasProperties) {
            return i;
        }
    }

    throw VulkanException("Tipo de memoria não encontrado",__FILE__,__LINE__);
}
void VulkanDevice::copyBuffer(VkBuffer srcBuffer, VkBuffer dstBuffer, VkDeviceSize size) {
    VkCommandBuffer commandBuffer = beginSingleTimeCommands();

    VkBufferCopy copyRegion{};
    copyRegion.size = size;
    vkCmdCopyBuffer(commandBuffer, srcBuffer, dstBuffer, 1, &copyRegion);

    endSingleTimeCommands(commandBuffer);
}
VkCommandBuffer VulkanDevice::beginSingleTimeCommands() {
    // 1. Alocar un command buffer temporal del pool existente
    VkCommandBufferAllocateInfo allocInfo{};
    allocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    allocInfo.commandPool = commandPool;
    allocInfo.commandBufferCount = 1;

    VkCommandBuffer commandBuffer;
    vkAllocateCommandBuffers(device, &allocInfo, &commandBuffer);

    // 2. Empezar a grabar, indicando que se va a usar UNA sola vez
    VkCommandBufferBeginInfo beginInfo{};
    beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;

    vkBeginCommandBuffer(commandBuffer, &beginInfo);

    return commandBuffer;
}

void VulkanDevice::endSingleTimeCommands(VkCommandBuffer commandBuffer) {
    vkEndCommandBuffer(commandBuffer);

    VkSubmitInfo submitInfo{};
    submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    submitInfo.commandBufferCount = 1;
    submitInfo.pCommandBuffers = &commandBuffer;

   VK_CHECK(vkQueueSubmit(graphicsQueue, 1, &submitInfo, VK_NULL_HANDLE));
    VK_CHECK(vkQueueWaitIdle(graphicsQueue)); // espera a que la GPU termine antes de continuar

    vkFreeCommandBuffers(device, commandPool, 1, &commandBuffer);
}
std::vector<char> VulkanDevice::compileShader(
    const std::string& srcCode,
    const std::vector<std::string>& macrosValues,
    const std::vector<std::string>& macrosNames, const std::filesystem::path& includes, const std::string& stage)
{
#ifndef _WIN32
    throw std::runtime_error("compileShader is only available on Windows");
#else

    if (macrosValues.size() != macrosNames.size())
        throw std::invalid_argument("Macros size mismatch");

    // ---- PIPE CREATION ----

    HANDLE stdinRead = nullptr, stdinWrite = nullptr;
    HANDLE stdoutRead = nullptr, stdoutWrite = nullptr;
    HANDLE stderrRead = nullptr, stderrWrite = nullptr;

    SECURITY_ATTRIBUTES sa{};
    sa.nLength = sizeof(sa);
    sa.bInheritHandle = TRUE;

    auto closeHandle = [](HANDLE& handle)
    {
        if (handle)
        {
            CloseHandle(handle);
            handle = nullptr;
        }
    };

    auto cleanup = [&]()
    {
        closeHandle(stdinRead);
        closeHandle(stdinWrite);
        closeHandle(stdoutRead);
        closeHandle(stdoutWrite);
        closeHandle(stderrRead);
        closeHandle(stderrWrite);
    };

    if (!CreatePipe(&stdinRead, &stdinWrite, &sa, 0) ||
        !CreatePipe(&stdoutRead, &stdoutWrite, &sa, 0) ||
        !CreatePipe(&stderrRead, &stderrWrite, &sa, 0))
    {
        DWORD error = GetLastError();
        cleanup();
        throw std::runtime_error("CreatePipe failed: " + std::to_string(error));
    }

    // Parent-only handles must not be inherited.

    SetHandleInformation(stdinWrite, HANDLE_FLAG_INHERIT, 0);
    SetHandleInformation(stdoutRead, HANDLE_FLAG_INHERIT, 0);
    SetHandleInformation(stderrRead, HANDLE_FLAG_INHERIT, 0);

    // ---- COMMAND CREATION ----
    //std::filesystem::path includesAbsolute = (std::filesystem::absolute(includes).lexically_normal());
    std::string command = "glslc -fshader-stage="+stage+" -I \""+includes.string()+"\" - -o -";

    for (size_t i = 0; i < macrosNames.size(); ++i)
    {
        command += " -D" + macrosNames[i] + "=" + macrosValues[i];
    }

    // CreateProcess requires a mutable command-line buffer.

    std::vector<char> cmd(command.begin(), command.end());
    cmd.push_back('\0');

    // ---- PROCESS CREATION ----

    STARTUPINFOA si{};
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESTDHANDLES;

    si.hStdInput = stdinRead;
    si.hStdOutput = stdoutWrite;
    si.hStdError = stderrWrite;

    PROCESS_INFORMATION pi{};

    BOOL success = CreateProcessA(
        nullptr,
        cmd.data(),
        nullptr,
        nullptr,
        TRUE,
        CREATE_NO_WINDOW,
        nullptr,
        nullptr,
        &si,
        &pi
    );

    if (!success)
    {
        DWORD error = GetLastError();
        cleanup();
        throw std::runtime_error("CreateProcess failed: " + std::to_string(error));
    }

    // Parent no longer needs the child's pipe ends.

    closeHandle(stdinRead);
    closeHandle(stdoutWrite);
    closeHandle(stderrWrite);

    // ---- STREAM COLLECTION ----

    std::vector<char> code;
    std::vector<char> errors;

    // Read stdout and stderr concurrently.

    auto readPipe = [](HANDLE pipe, std::vector<char>& output)
    {
        char buffer[4096];
        DWORD bytesRead;

        while (ReadFile(pipe, buffer, sizeof(buffer), &bytesRead, nullptr)
               && bytesRead > 0)
        {
            output.insert(output.end(), buffer, buffer + bytesRead);
        }
    };

    std::thread stdoutThread(readPipe, stdoutRead, std::ref(code));
    std::thread stderrThread(readPipe, stderrRead, std::ref(errors));

    // Write GLSL source to stdin concurrently.

    std::thread stdinThread([&]()
    {
        size_t offset = 0;

        while (offset < srcCode.size())
        {
            DWORD written = 0;

            DWORD chunk = static_cast<DWORD>(
                std::min(srcCode.size() - offset,
                         static_cast<size_t>(MAXDWORD))
            );

            if (!WriteFile(stdinWrite, srcCode.data() + offset,
                           chunk, &written, nullptr) || written == 0)
                break;

            offset += written;
        }

        // Closing stdin sends EOF to glslc.
        closeHandle(stdinWrite);
    });

    // Wait for all streams to finish.

    stdinThread.join();
    stdoutThread.join();
    stderrThread.join();

    WaitForSingleObject(pi.hProcess, INFINITE);

    DWORD exitCode = 0;
    GetExitCodeProcess(pi.hProcess, &exitCode);

    // ---- CLEANUP ----

    cleanup();

    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);

    if (exitCode != 0)
    {
        throw ShaderCompileException(
            "glslc compilation failed:\n" +
            std::string(errors.begin(), errors.end()),srcCode
        );
    }

    return code;

#endif
}
