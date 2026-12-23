
#include <imGUI/imgui_impl_sdl3.h>
#include "../App/App.h"
#include "../App/Window.h"
#include "../Registry/Scenes.h"
#include "../TRASH/renderer/Camera.h"
#include "../renderer/VulkanRenderer/VulkanRenderer.h"
#include "../TRASH/renderer/UniformBuffer.h"
#include "../renderer/VulkanRenderer/VulkanDevice.h"
#include "../TRASH/renderer/FrameBufferObject.h"
#include "../TRASH/renderer/Pipeline.h"

void App::manageEvents() {
    SDL_Event event;
    movedMouse = false;
    while (SDL_PollEvent(&event)) {
        //ImGui_ImplSDL3_ProcessEvent(&event);TODO
        if (event.type == SDL_EVENT_QUIT) {
           
          running = false;
          continue;
        }

        if (event.type == SDL_EVENT_KEY_DOWN) {
            switch (event.key.key) {
                case SDLK_ESCAPE:

                    running = false;
                    break;
                case SDLK_F11:
                    this->window->toggleFullscreen();
                    break;
                case SDLK_F3:

                    this->F3Mode = !this->F3Mode;
                    if (F3Mode)
                    {
                        FrameBuffers::defaultFrameBuffer->addScene(Scenes::renderAxis);
                        Menus::openMenu(F3_MENU_ID);
                    } else
                    {
                        FrameBuffers::defaultFrameBuffer->removeScene(Scenes::renderAxis);
                        Menus::closeMenu(F3_MENU_ID);
                    }
                    break;
                case SDLK_T:
                    if (editorMode) {
                        window->hideMouse();
                        Menus::closeMenu(EDITOR_MENU_ID);
                    } else {
                        window->showMouse();
                        Menus::openMenu(EDITOR_MENU_ID);
                    }
                    this->editorMode = !this->editorMode;
                    break;
                default:
                    break;
            }
        } else if (event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED) {
            std::cout << "Window close requested." << std::endl;
            running = false;
        } else if (event.type == SDL_EVENT_WINDOW_RESIZED) {
            onFBOResolutionChange();
            try
            {
                renderer->recreateSwapChain();
            } catch (std::exception& e)
            {
                std::cerr << "Render error resizing screen: " << e.what() << std::endl;
            }

        }  if (event.type == SDL_EVENT_MOUSE_MOTION) {
            mouseMotion = event.motion;
            movedMouse = true;


        }
    }

}
void App::managePlayerMovement() {
    const bool* keys = SDL_GetKeyboardState(nullptr);


    mat3 cameraWorldMatrix = player->camera->getWorldMatrix();


    vec3 delta = vec3();
    if (keys[SDL_SCANCODE_SPACE])
    {
        delta = delta + cameraWorldMatrix[0];

    }
    if (keys[SDL_SCANCODE_W]) {
        delta = delta +cameraWorldMatrix[1];

    }
    if (keys[SDL_SCANCODE_S]) {
        delta =delta - cameraWorldMatrix[1];

    }
    if (keys[SDL_SCANCODE_A]) {
        delta =delta + cameraWorldMatrix[2];

    }
    if (keys[SDL_SCANCODE_D]) {
        delta =delta - cameraWorldMatrix[2];

    }
    if (keys[SDL_SCANCODE_LSHIFT]) {
        delta =delta - cameraWorldMatrix[0];

    }
    if (delta.x != 0 || delta.y != 0 || delta.z != 0) {
        delta = normalize(delta);
        delta = delta*player->speed;
        if (keys[SDL_SCANCODE_LCTRL]) {
            delta = delta*player->speedMultiplier;
        }
        player->move(delta);
        Uniforms::onPlayerRenderUpdate();
    }
}
void App::onFBOResolutionChange() const {
    vkDeviceWaitIdle(renderer->getVulkanDevice()->getDevice());
    FrameBuffers::defaultFrameBuffer->changeResolution(window->getWidth()*player->getPlayerCameraSettings()->fboResolutionMultiplier, window->getHeight()*player->getPlayerCameraSettings()->fboResolutionMultiplier);

    Pipelines::updatePostProcessPipelinesDescriptors(player->getPlayerCameraSettings()->MSAAsamples > 0);

}
void App::manageCameraRotation(SDL_MouseMotionEvent event) {
        if (!movedMouse) return;

        vec4 cameraRotation =  player->camera->getCameraRotation();
        float realSensibility =  player->rotationSensitivity;
        vec3 newFacing(cameraRotation.x + event.xrel* realSensibility, cameraRotation.y - event.yrel * realSensibility, cameraRotation.z);
         player->setRotation(newFacing.x,newFacing.y,newFacing.z,cameraRotation.w);
        Uniforms::cameraUniform->addIndexToQueue(Uniforms::CameraUBO::VIEW_PROJECTION_MATRIX);
        Uniforms::cameraUniform->addIndexToQueue(Uniforms::CameraUBO::VIEW_DIR);
}
