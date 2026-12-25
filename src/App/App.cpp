
/**
 * @file App.cpp
 * @brief App class implementation.
 * @author Miguel Velasco
 */

#include "App.h"

#include <iostream>
#include <span>
#include <thread>

#include "MeshGenerator.h"
#include "Window.h"
#include "glm/glm.hpp"
#include "glm/gtc/matrix_transform.hpp"

ShaderHandle shader;
MeshHandle mesh;
UniformArrayHandle lightUniform;
struct Light
{
    alignas(16) glm::vec3 position;
    alignas(16) glm::vec3 color;
};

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

        //Criar coisas para renderizar
        VertexLayoutHandle vertexLayout = renderer->registerVertexLayout(DataType::Vec3,DataType::Vec3);
        GraphicShaderSettings settings;
        settings.cullMode  = CullMode::Back;
        settings.frontFace = FrontFace::CounterClockwise;
        settings.uniformSlots ={{1},{2}};
        shader = renderer->registerShaderFromSrc("assets/shaders","default",vertexLayout,settings);
        std::vector<float> vertices;
        std::vector<uint32_t> indices;
        MeshGenerator::generateSphereMesh(vertices,indices);
        std::span<const float> floats(vertices);

        std::span<const std::byte> bytes = std::as_bytes(floats);
        MeshData data = {.vertices = bytes,.indices = indices,.layout = vertexLayout};
        mesh = renderer->registerMesh(data);

        struct Color
        {
            float r = 1.0f;
            float g = 1.0f;
            float b = 1.0;
        };
        Color col = {};
        auto uniform = renderer->registerUniformBuffer<float,float,float>();
        lightUniform = renderer->registerUniformArray(lights);
        lights[0].color = glm::vec3(0.0f, 1.0f, 1.0f);
        lights[1].color = glm::vec3(1.0f, 0.0f, 0.0f);
        lights[1].position = +glm::vec3(0.0f,.51f,0.0f);
        renderer->linkUniformArrayToShader(lightUniform,shader,1);
        renderer->setUniformField<0>(uniform,col.r);
        renderer->setUniformField<1>(uniform,col.g);
        renderer->setUniformField<2>(uniform,col.b);
        renderer->setUniformArray(lightUniform, lights);
        renderer->linkUniformToShader(uniform,shader,0);
        //Finally execution loop
        executionLoop();
    } catch (std::exception& e)
    {
        std::cerr << e.what() << std::endl;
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
                constexpr float speed  = 1.5f; // rad/s, una vuelta cada ~4 s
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
                renderer->setUniformArray(lightUniform,&lights[0],0);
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
            renderer->draw(renderer->getScreenRenderTarget(),mesh,shader);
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
        } catch (std::exception& e)
        {
            std::cerr << e.what() << std::endl;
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
