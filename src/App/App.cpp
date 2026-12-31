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
#include "../World/Player.h"
#include <ImGui/imgui.h>

#include "imGUI/imgui_impl_sdl3.h"

App::App()
{
    try
    {

        ImGui::CreateContext();
        window = new Window();
        window->setRelativeMouse(true);
        window->setKeyDownEvent([this](uint32_t keyCode)-> void { this->onKeyDown(keyCode); });
        window->setKeyUpEvent([this](uint32_t keyCode)-> void { this->onKeyUp(keyCode); });
        window->setWindowResizeEvent([this](uint32_t width, uint32_t height)-> void { onWindowResize(width, height); });
        window->setMouseMoveEvent([this](float dx, float dy)-> void { onMouseMotion(dx, dy); });
        window->setWindowQuitEvent([this]()-> void { onWindowQuit(); });
        window->setKeyPressedEvent([this](uint32_t keyCode)-> void { this->onKeyPressed(keyCode); });

        const NativeHandle nativeHandle = window->getHandle();
        renderer = std::make_unique<Renderer>(nativeHandle.hwnd, nativeHandle.hinstance);


        imguiLayer =std::make_unique<ImGuiLayer>(*renderer.get());

        world = std::make_unique<World>();
        user = &world->createPlayer();
        user->getCamera().setPosition(vec3(7.0f, 6.0f, 8.0f)); // a unas 12 unidades del origen
        user->getCamera().setRotation(-131.2f, -29.4f, 0.0f); // yaw, pitch, roll: mira al origen
        user->getCamera().setPerspective(40.0f, // coincide con TAN_HALF del shader
                                  static_cast<float>(renderer->getScreenWidth()) / renderer->getScreenHeight(),
                                  0.1f, 100.0f);


        // Bola central
        Entity& center = world->createEntity();
        center.position = vec3(0.0f);
        center.rotation = vec3(0.0f);
        center.scale = vec3(1.0f);
        center.color = vec3(1.0f);

        // Bola luminosa que orbita
        LightEntity& light = world->createLightEntity();
        light.entity.position = vec3(5.0f, 0.0f, 0.0f);
        light.entity.rotation = vec3(0.0f);
        light.entity.scale = vec3(0.5f);
        light.entity.color = vec3(1.0f);

        worldInterpreter = std::make_unique<WorldInterpreter>(*world, *renderer, user->getCamera());
        executionLoop();
    }
    catch (const std::exception& e)
    {
        std::cout << e.what() << std::endl;
    }
}

App::~App()
{
    imguiLayer.reset();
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
                const vec3 front = user->getCamera().getViewDirection();
                const vec3 right = user->getRight();
                const vec3 up    = user->getCamera().getUp();

                vec3 dir = front * float(input.forward - input.back)
                         + right * float(input.right - input.left)
                         + up    * float(input.up - input.down);

                if (dot(dir, dir) > 0.0f) dir = normalize(dir);   // en diagonal no va más rápido
                user->move(dir * userSpeed);

                constexpr float radius = 5.0f;
                constexpr float speed = 0.5f; // rad/s
                const float t = std::chrono::duration<float>(Clock::now() - loopStartTime).count();
                const glm::vec4 circle(glm::cos(t * speed) * radius, 0.0f, glm::sin(t * speed) * radius, 0.0f);
                const glm::mat4 tilt = glm::rotate(glm::mat4(1.0f), glm::radians(55.0f),
                                                   glm::normalize(glm::vec3(1.0f, 0.3f, 0.6f)));
                world->getLightEntities()[0]->entity.position = glm::vec3(tilt * circle);
                world->update();
                timeAcc -= minNsPerTick;
            }

            imguiLayer->newFrame();


            ImGui_ImplSDL3_NewFrame();
            ImGui::NewFrame();
            ImGui::Begin("HEY");
            ImGui::End();
            ImGui::Render();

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

void App::onKeyDown(uint32_t keyCode)
{
    switch (keyCode)
    {

    default:
        break;
    }
}

void App::onKeyUp(uint32_t keyCode)
{
    setMoveKey(keyCode, false);
    switch (keyCode){
    default:
        break;
    }
}

void App::onWindowResize(int width, int height)
{
    worldInterpreter->resizeRenderTargets(width, height);

}

void App::onWindowQuit()
{
    running = false;
}

void App::onMouseMotion(float dx, float dy)
{
    Camera& camera = user->getCamera();
    vec3 rotation =camera.getCameraRotation();
    rotation.x += dx*userSensibility;
    rotation.y += -dy*userSensibility;
    camera.setRotation(rotation.x,rotation.y,rotation.z);
}

void App::onKeyPressed(uint32_t keyCode)
{
    setMoveKey(keyCode, true);
    switch (keyCode)
    {

    case static_cast<uint32_t>(Key::F11)://F11
        window->toggleFullscreen();
        break;
    case static_cast<uint32_t>(Key::ESCAPE)://ESC
        running = false;
        break;
    default:
        break;
    }
}
void App::setMoveKey(uint32_t keyCode, bool pressed)
{
    switch (keyCode) {
    case 'w': input.forward = pressed; break;
    case 's': input.back    = pressed; break;
    case 'a': input.left    = pressed; break;
    case 'd': input.right   = pressed; break;
    case ' ': input.up      = pressed; break;
    case static_cast<uint32_t>(Key::LSHIFT): input.down = pressed; break;
    default: break;
    }
}


void App::renderGUI() {}
