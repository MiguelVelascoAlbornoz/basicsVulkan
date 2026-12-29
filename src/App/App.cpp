/**
 * @file App.cpp
 * @brief App class implementation.
 * @author Miguel Velasco
 */
#include "App.h"

#include <chrono>
#include <iostream>
#include <thread>

#include "Window.h"
#include "WorldInterpreter/WorldInterpreter.h"
#include "../World/World.h"
#include "../renderer/common/RendererException.h"
#include <glm/gtc/matrix_transform.hpp>
#include "../World/Camera.h"

App::App()
{
    try
    {
        window = new Window();
        const NativeHandle nativeHandle = window->getHandle();
        renderer = std::make_unique<Renderer>(nativeHandle.hwnd, nativeHandle.hinstance);

        world = std::make_unique<World>();
        Camera& camera = world->createCamera();
        camera.setPosition(vec3(10.0f,12.0f,10.0f));


        // Bola central
        Entity& center = world->createEntity();
        center.position = glm::vec3(0.0f);
        center.rotation = glm::vec3(0.0f);
        center.scale = glm::vec3(1.0f);
        center.color = glm::vec3(1.0f);

        // Bola luminosa que orbita
        LightEntity& light = world->createLightEntity();
        light.entity.position = vec3(5.0f, 0.0f, 0.0f);
        light.entity.rotation = vec3(0.0f);
        light.entity.scale = vec3(0.5f);
        light.entity.color = vec3(1.0f);

        worldInterpreter = std::make_unique<WorldInterpreter>(*world, *renderer, camera);
        executionLoop();
    }
    catch (const std::exception& e)
    {
        std::cout << e.what() << std::endl;
    }
}

App::~App()
{
    worldInterpreter.reset(); // usa el renderer
    renderer.reset();         // usa la ventana
    delete window;
}

void App::executionLoop()
{
    using Clock = std::chrono::steady_clock;
    using Nanoseconds = std::chrono::nanoseconds;

    constexpr Nanoseconds minNsPerCycle{1'000'000'000 / 100};
    constexpr Nanoseconds minNsPerTick{1'000'000'000 / 100};
    constexpr unsigned int maxTicksPerCycle = 5;

    Nanoseconds timeAcc{0};
    const auto loopStartTime = Clock::now();
    auto lastCycleTime = loopStartTime;

    while (running)
    {
        try
        {
            const auto cycleStartTime = Clock::now();
            timeAcc += cycleStartTime - lastCycleTime;
            lastCycleTime = cycleStartTime;

            window->pollEvents();

            // Simulación a paso fijo
            for (unsigned int ticks = 0; timeAcc >= minNsPerTick && ticks < maxTicksPerCycle; ++ticks)
            {
                constexpr float radius = 5.0f;
                constexpr float speed = 0.5f; // rad/s
                const float t = std::chrono::duration<float>(Clock::now() - loopStartTime).count();
                const glm::vec4 circle(glm::cos(t * speed) * radius, 0.0f, glm::sin(t * speed) * radius, 0.0f);
                const glm::mat4 tilt = glm::rotate(glm::mat4(1.0f), glm::radians(55.0f),
                                                   glm::normalize(glm::vec3(1.0f, 0.3f, 0.6f)));
                world->getLightEntities()[0]->entity.position = glm::vec3(tilt * circle);
                timeAcc -= minNsPerTick;
            }

            worldInterpreter->drawEntities();
            renderer->endFrame();

            std::this_thread::sleep_until(cycleStartTime + minNsPerCycle);
        }
        catch (const RecoverableError& e)
        {
            std::cerr << e.what() << std::endl;
            renderer->discardFrame();
        }
        catch (const std::exception& e)
        {
            std::cerr << e.what() << std::endl;
            running = false;
        }
    }
}

void App::renderGUI() {}