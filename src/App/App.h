/**
 * @file App.h
 * @brief App class declaration and all his features.
 * @author Miguel Velasco
 */
#ifndef APP_H
#define APP_H

#include <memory>
#include "../Renderer/common/Renderer.h"
#include <imGUI/ImGuiLayer.h>
class Camera;
class World;
class Player;
class Window;
class VulkanRenderer;
class WorldInterpreter;
/**
 * @brief The App class serves as the main application class that manages the window, renderer, and the main execution loop. It initializes the window and renderer, handles events, and updates the display in a continuous loop until the application is closed.
 * The App class is responsible for creating the main window and renderer, managing events such as user
 */
class App {
public:

    Window* window = nullptr; /**< window pointer, must be deleted must be deleted and end*/
    std::unique_ptr<Renderer> renderer; /**< renderer pointer, must be deleted at end */
    std::unique_ptr<WorldInterpreter> worldInterpreter;
    std::unique_ptr<World> world;
    App();
    ~App();

    bool editorMode = false;
    bool F3Mode = false;
    uint64_t cycleStartTimeNS = 0; /**< Exact time of start of the current cycle **/
    uint64_t cycleDeltaTimeNS = 0; /**< Delay in nano seconds of a entire cycle of execution. From start to start of the while. */

    uint64_t tickDeltaTimeNS = 0; /**< Delay between the start and the start of the past tick. **/
    uint64_t tickStartTimeNS = 0; /**< Exact time of start of the current tick **/

    uint64_t cyclesPerSecond = 0;
    uint64_t ticksPerSecond = 0;
    bool movedMouse;

private:

    struct MoveInput {
        bool forward = false, back = false, left = false, right = false, up = false, down = false;
    } input;
    float userSensibility = 0.1;
    /**
     * @brief Main execution loop of the application.
     */
    void executionLoop();
    void onKeyDown(uint32_t keyCode);
    void onKeyUp(uint32_t keyCode);
    void onWindowResize(int width, int height);
    void onWindowQuit();
    void onMouseMotion(float x, float y);
    void onKeyPressed(uint32_t keyCode);
    void setMoveKey(uint32_t keyCode, bool pressed);
    void renderGUI();
    Player* user;
    float userSpeed = 0.1;
    /** */
    std::unique_ptr<ImGuiLayer> imguiLayer;
    bool running = true; /**< Estado do loop */
};




#endif

