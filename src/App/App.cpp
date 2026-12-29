
/**
 * @file App.cpp
 * @brief App class implementation.
 * @author Miguel Velasco
 */

#include "App.h"

#include <algorithm>
#include <iostream>
#include <span>
#include <thread>

#include "MeshGenerator.h"
#include "Window.h"
#include "glm/glm.hpp"
#include "glm/gtc/matrix_transform.hpp"
#include "../renderer/common/RendererException.h"

#include <glm/gtc/quaternion.hpp>

#include "ShaderLoader.h"

ShaderHandle shader;
MeshHandle mesh;
MeshHandle quadMesh;
ShaderHandle noLightShader;
ShaderHandle postProcessShader;
RenderTargetHandle sceneRenderTarget;
std::vector<ResourceSetHandle> sets;
// rotation: ángulos de Euler en radianes (x, y, z)
inline glm::mat4 getModelMatrix(const glm::vec3& position,
                                const glm::vec3& scale,
                                const glm::vec3& rotation)
{
    const glm::mat4 T = glm::translate(glm::mat4(1.0f), position);
    const glm::mat4 R = glm::mat4_cast(glm::quat(rotation)); // X, luego Y, luego Z
    const glm::mat4 S = glm::scale(glm::mat4(1.0f), scale);
    return T * R * S;
}
struct Light
{
    glm::vec3 position;
    float radius;
    alignas(16) glm::vec3 color;
};
UniformArrayHandle<Light> lightUniform;
static Light lights[2];
App::App() {
    try
    {
        //Initizialise window
        window = new Window();
        NativeHandle nativeHandle = window->getHandle();
        //Initialize renderer
        renderer = std::make_unique<Renderer>(nativeHandle.hwnd,nativeHandle.hinstance);

#ifdef _DEBUG
        std::cout << "Renderer initialized successfully." << std::endl;
#endif

        //Criar vertex layout
        VertexLayoutHandle vertexLayout = renderer->registerVertexLayout(DataType::Vec3,DataType::Vec3);
        VertexLayoutHandle postProcessVertexLayout = renderer->registerVertexLayout(DataType::Vec2);
        //Criar shader stages (basicamente compilacion de un src)
        ShaderStageDesc fragmentDesc;
        fragmentDesc.type = ShaderType::Fragment;
        fragmentDesc.src = ShaderLoader::readFile("assets/shaders/frag/default.frag");
        ShaderStageHandle fragmentShader = renderer->registerShaderStage(fragmentDesc);
        ShaderStageDesc fragmentNoLightDesc;
        fragmentDesc.type = ShaderType::Fragment;
        fragmentDesc.src = ShaderLoader::readFile("assets/shaders/frag/no_light.frag");
        ShaderStageHandle fragmentNoLight = renderer->registerShaderStage(fragmentDesc);
        ShaderStageDesc vertexDesc;
        vertexDesc.type = ShaderType::Vertex;
        vertexDesc.src = ShaderLoader::readFile("assets/shaders/vert/default.vert");
        ShaderStageHandle vertexShader = renderer->registerShaderStage(vertexDesc);
        ShaderStageHandle postProcessFragment =renderer->registerShaderStage({.type = ShaderType::Fragment,.src =ShaderLoader::readFile("assets/shaders/frag/postProcess.frag")});
        ShaderStageHandle postProcessVertex =renderer->registerShaderStage({.type = ShaderType::Vertex,.src =ShaderLoader::readFile("assets/shaders/vert/postProcess.vert")});

        //Resources
        std::vector<ResourceBinding> bindings = {{.binding = 0,.type = BindingType::UniformBuffer}};
        ResourceLayoutHandle resourceLayout = renderer->registerResourceLayout(bindings);
        sets.push_back(renderer->registerResourceSet(resourceLayout));
        bindings = {{.binding = 0,.type = BindingType::Texture},{.binding = 1,.type = BindingType::Texture}};
        ResourceLayoutHandle postProcessResourcesLayout = renderer->registerResourceLayout(bindings);
        sets.push_back(renderer->registerResourceSet(postProcessResourcesLayout));
        //Shader
        GraphicShaderSettings settings;
        settings.cullMode  = CullMode::Back;
        settings.frontFace = FrontFace::CounterClockwise;
        settings.resourceLayouts = {resourceLayout};
        settings.pushConstantsSize = sizeof(glm::mat4);

        std::vector stages = {vertexShader,fragmentShader};
        shader = renderer->registerShader(vertexLayout,settings,stages);


        stages = {vertexShader,fragmentNoLight};
        noLightShader = renderer->registerShader(vertexLayout,settings,stages);

        settings = {};
        settings.resourceLayouts = {resourceLayout,postProcessResourcesLayout};
        stages  = {postProcessFragment,postProcessVertex};
        postProcessShader = renderer->registerShader(postProcessVertexLayout,settings,stages);

        //Criar os meshes
        std::vector<float> vertices;
        std::vector<uint32_t> indices;
        MeshGenerator::generateSphereMesh(vertices,indices);
        std::span<const float> floats(vertices);
        std::span<const std::byte> bytes = std::as_bytes(floats);
        MeshData data = {.vertices = bytes,.indices = indices};
        mesh = renderer->registerMesh(data,vertexLayout);
        vertices = {};
        indices = {};
        MeshGenerator::generateQuadMesh(vertices,indices);

        floats = std::span<const float>(vertices);
         bytes = std::as_bytes(floats);
         data = {.vertices = bytes,.indices = indices};
        quadMesh = renderer->registerMesh(data,postProcessVertexLayout);

        //RenderTargets
        RenderTargetSettings targetSettings;
        targetSettings.width = window->getWidth();
        targetSettings.height = window->getHeight();
        targetSettings.sampledDepth = true;
        sceneRenderTarget = renderer->registerRenderTarget(targetSettings);
        renderer->setClearColor(sceneRenderTarget,0.015,0.060,0.055);

        //uniforms
        lights->color = glm::vec3(1.0f);
        lights->radius =0.5;
        lightUniform = renderer->registerUniformArray<Light>(std::size(lights));
        renderer->linkUniform(sets[0],0,lightUniform);
        renderer->setUniformArray(lightUniform, lights);

        SamplerSettings sampler = {.filter = Filter::Linear,.address = AddressMode::ClampToEdge};
        RenderTargetHandle* a = &sceneRenderTarget;
        renderer->linkTexture(sets[1],0,a,sampler,TargetImage::Color);
        renderer->linkTexture(sets[1],1,a,sampler,TargetImage::Depth);
        //Finally execution loop
        executionLoop();
    } catch (const std::exception& e)
    {
        std::cout << e.what() << std::endl;
    }

}

void App::executionLoop()
{
    using Clock = std::chrono::steady_clock;
    using Nanoseconds = std::chrono::nanoseconds;
    constexpr uint64_t NS_PER_SECOND = 1'000'000'000ULL;

    Nanoseconds timeAcc{0};

    auto lastCycleTime = Clock::now();
    auto lastStatsTime = lastCycleTime;

    constexpr unsigned int maxTicksUntilOverflow = 5;
    int maxCycles = 100;
    int maxTicks = 100;
    uint64_t cyclesCounter = 0;
    uint64_t ticksCounter = 0;

    auto loopStartTime = Clock::now();
    while (running)
    {
        try
        {
            // Obtener límites de frecuencia
            //const auto maxCycles = player->getPlayerCameraSettings()->maxCyclesPerSecond;
            //const auto maxTicks = player->getPlayerCameraSettings()->maxTicksPerSecond;

            if (maxCycles == 0 || maxTicks == 0)
                continue;

            const auto minNsPerCycle = Nanoseconds(NS_PER_SECOND / maxCycles);

            const auto minNsPerTick = Nanoseconds(NS_PER_SECOND / maxTicks);

            // --------------------------------
            // PREPARE TIME VARIABLES
            // --------------------------------

            const auto cycleStartTime = Clock::now();

            const auto cycleDeltaTime = std::chrono::duration_cast<Nanoseconds>(
                cycleStartTime - lastCycleTime
            );

            lastCycleTime = cycleStartTime;

            timeAcc += cycleDeltaTime;

            // --------------------------------
            // EVENTS
            // --------------------------------

            // manageEvents();
                window->pollEvents();
            // --------------------------------
            // SIMULATION TICKS
            // --------------------------------

            unsigned int ticks = 0;

            while (timeAcc >= minNsPerTick &&
                   ticks < maxTicksUntilOverflow)
            {
                // Fixed timestep: cada tick representa el mismo intervalo.
                tickDeltaTimeNS = minNsPerTick.count();
                constexpr float radius = 5.0f;
                constexpr float speed  = 0.5f; // rad/s, una vuelta cada ~4 s
                const float t = std::chrono::duration<float>(Clock::now() - loopStartTime).count();
                // 1. Círculo plano alrededor de (0,0,0)
                const glm::vec4 circle(glm::cos(t * speed) * radius,
                                       0.0f,
                                       glm::sin(t * speed) * radius,0.0f);

                // 2. Inclinar el plano del círculo sobre un eje raro
                const glm::mat4 tilt = glm::rotate(glm::mat4(1.0f),
                                                   glm::radians(55.0f),
                                                   glm::normalize(glm::vec3(1.0f, 0.3f, 0.6f)));
                lights[0].position = glm::vec3(tilt * circle);
                renderer->setUniformArrayElement(lightUniform,0,lights[0]);
                // managePlayerMovement();

                //if (!editorMode)
                // manageCameraRotation(mouseMotion);

                timeAcc -= minNsPerTick;

                ticks++;
                ticksCounter++;
            }

            // --------------------------------
            // GUI
            // --------------------------------
            //renderer->draw(renderer->getScreenRenderTarget())
            glm::mat4 centerObject = getModelMatrix(glm::vec3(),glm::vec3(1.0f,1.0f,1.0f),glm::vec3());
            PushData push = renderer->toPushData(centerObject);
            renderer->draw(sceneRenderTarget,mesh,shader,{sets[0]}, push);
            centerObject = getModelMatrix(lights[0].position,glm::vec3(lights[0].radius),glm::vec3());
             push = renderer->toPushData(centerObject);
            renderer->draw(sceneRenderTarget,mesh,noLightShader,{sets[0]}, push);
            renderer->draw(renderer->getScreenRenderTarget(),quadMesh,postProcessShader,{sets[0],sets[1]}, {});
            renderer->endFrame();
            // renderGUI();

            // --------------------------------
            // VULKAN RENDER
            // --------------------------------

            //renderer->update();

            // --------------------------------
            // DEBUG STATISTICS
            // --------------------------------

            const auto now = Clock::now();

            const auto statsElapsed = std::chrono::duration_cast<Nanoseconds>(
                now - lastStatsTime
            );

            if (statsElapsed >= std::chrono::seconds(1))
            {
                const double elapsedSeconds =
                    std::chrono::duration<double>(statsElapsed).count();

                cyclesPerSecond = static_cast<int>(
                    cyclesCounter / elapsedSeconds
                );

                ticksPerSecond = static_cast<int>(
                    ticksCounter / elapsedSeconds
                );

                lastStatsTime = now;

                cyclesCounter = 0;
                ticksCounter = 0;
            }

            cyclesCounter++;

            // --------------------------------
            // LIMIT CYCLES PER SECOND
            // --------------------------------

            const auto cycleDeadline = cycleStartTime + minNsPerCycle;
            std::this_thread::sleep_until(cycleDeadline);
        } catch (const RecoverableError& e) {
            std::cerr << e.what() << std::endl;
            renderer->discardFrame();   // nuevo: queues.clear();
        } catch (const std::exception& e) {  // FatalError y el resto
            std::cerr << e.what() << std::endl;
            running = false;
        }
    }
}
void App::renderGUI() {
    // 1. Preparar frame de ImGui (antes de tocar el command buffer)
   // ImGui_ImplSDL3_NewFrame();
    //ImGui_ImplVulkan_NewFrame();
    //ImGui::NewFrame();


   // Menus::drawMenus();

   // ImGui::Render();
}
