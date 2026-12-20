


#include "../Registry/Registry.h"
#include "../App/App.h"

#ifndef PROJECT_NAME /** @brief .exe file and window name*/
#define PROJECT_NAME "Unknown"
#endif
#ifndef PROJECT_VERSION /** @brief Version of the project*/
#define PROJECT_VERSION "0.0.0"
#endif
//#define SDL_MAIN_HANDLED
//#include <SDL3/SDL.h>
//#include <SDL3/SDL_vulkan.h>
//#include <Vulkan/vulkan.h>

//#include <stbImage/stb_image.h>
//#include <stbImage/stb_image_write.h>

//#include <imGUI/imgui.h>
//#include <imGUI/imgui_impl_sdl3.h>
//#include <imGUI/imgui_impl_vulkan.h>

//#include <cstdio>
//#include <vector>
/*
static void WriteToVector(void* ctx, void* data, int size)
{
    auto* v = static_cast<std::vector<unsigned char>*>(ctx);
    v->insert(v->end(), (unsigned char*)data, (unsigned char*)data + size);
}

int main()
{
    int fails = 0;

    // 1. SDL3
    if (SDL_Init(SDL_INIT_VIDEO))
        std::printf("[OK]   SDL3 version %d\n", SDL_GetVersion());
    else { std::printf("[FAIL] SDL3: %s\n", SDL_GetError()); fails++; }

    // 2. SDL3 + Vulkan: extensiones que necesita SDL
    Uint32 extCount = 0;
    const char* const* exts = SDL_Vulkan_GetInstanceExtensions(&extCount);
    if (exts && extCount > 0)
        std::printf("[OK]   SDL_Vulkan: %u extensiones\n", extCount);
    else { std::printf("[FAIL] SDL_Vulkan: %s\n", SDL_GetError()); fails++; }

    // 3. Vulkan: version del loader y creación de instancia
    uint32_t apiVersion = 0;
    if (vkEnumerateInstanceVersion(&apiVersion) == VK_SUCCESS)
        std::printf("[OK]   Vulkan loader %u.%u.%u\n",
                    VK_VERSION_MAJOR(apiVersion), VK_VERSION_MINOR(apiVersion), VK_VERSION_PATCH(apiVersion));
    else { std::printf("[FAIL] Vulkan loader\n"); fails++; }

    VkApplicationInfo app{ VK_STRUCTURE_TYPE_APPLICATION_INFO };
    app.apiVersion = VK_API_VERSION_1_1;
    VkInstanceCreateInfo ci{ VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO };
    ci.pApplicationInfo = &app;
    ci.enabledExtensionCount = extCount;
    ci.ppEnabledExtensionNames = exts;
    VkInstance instance = VK_NULL_HANDLE;
    if (vkCreateInstance(&ci, nullptr, &instance) == VK_SUCCESS)
    {
        uint32_t gpuCount = 0;
        vkEnumeratePhysicalDevices(instance, &gpuCount, nullptr);
        std::printf("[OK]   vkCreateInstance, GPUs: %u\n", gpuCount);
        vkDestroyInstance(instance, nullptr);
    }
    else { std::printf("[FAIL] vkCreateInstance\n"); fails++; }

    // 4. stb_image + stb_image_write: escribir un PNG 2x2 en memoria y volver a leerlo
    unsigned char pixels[2 * 2 * 4] = { 255,0,0,255, 0,255,0,255, 0,0,255,255, 255,255,255,255 };
    std::vector<unsigned char> png;
    stbi_write_png_to_func(WriteToVector, &png, 2, 2, 4, pixels, 2 * 4);
    int w, h, c;
    unsigned char* img = stbi_load_from_memory(png.data(), (int)png.size(), &w, &h, &c, 4);
    if (img && w == 2 && h == 2) std::printf("[OK]   stb_image / stb_image_write\n");
    else { std::printf("[FAIL] stb\n"); fails++; }
    stbi_image_free(img);

    // 5. ImGui (núcleo)
    IMGUI_CHECKVERSION();
    ImGuiContext* ctx = ImGui::CreateContext();
    if (ctx) std::printf("[OK]   ImGui %s\n", ImGui::GetVersion());
    else { std::printf("[FAIL] ImGui\n"); fails++; }

    // 6. Backends de ImGui: basta con referenciar los símbolos para forzar el enlace
    volatile void* b1 = (void*)&ImGui_ImplSDL3_Shutdown;
    volatile void* b2 = (void*)&ImGui_ImplVulkan_Shutdown;
    std::printf("[OK]   backends ImGui sdl3 y vulkan enlazados (%p, %p)\n", (void*)b1, (void*)b2);

    ImGui::DestroyContext(ctx);
    SDL_Quit();

    std::printf(fails ? "\nHAY %d FALLOS\n" : "\nTODO CORRECTO\n", fails);
    return fails;
}
*/
int main() {

    #ifdef _DEBUG
    std::cout << "Project: " << PROJECT_NAME << std::endl;
    std::cout << "Version: " << PROJECT_VERSION << std::endl;
    std::cout << "Engine Version: " << ENGINE_VERSION << std::endl;
    std::cout << "Debug Mode" << std::endl;
    #else
    std::cout << "Release Mode" << std::endl;
    #endif

    auto app = App(Registry::registryCallback);

    return 0;
}