/**
 * @file Window.h
 * @brief Window class declaration and all his features.
 * @author Miguel Velasco
 */
#ifndef WINDOW_H
#define WINDOW_H



#define DEFAULT_REDUCTION_FACTOR 1.5f /**< @brief Default reduction factor for window size when not in fullscreen mode. */
#include <cstdint>
#include <functional>


struct NativeHandle {
    void* hwnd = nullptr;       // HWND
    void* hinstance = nullptr;  // HINSTANCE
};


enum class Key : uint32_t {
    ESCAPE = 0x110000,   // primer valor después de Unicode
    LSHIFT,
    F1, F2, F3, F4, F5, F6, F7, F8, F9, F10, F11, F12
};

struct SDL_Window;
/**
 * @brief The Window class encapsulates the creation and management of an SDL window, including event handling and error management.
 * It provides methods to initialize the window, manage events, and check for initialization errors. 
 */
class Window {
public:

    Window();
    /**
     * @brief Constructor of the Window class.
     * @details Initializes SDL, creates the window . If any of these steps fail, it sets the error flag to true. isError() can be used to check if the initialization was successful.
     * @param width The width of the window to be created.
     * @param height The height of the window to be created.
     */
    Window(int width, int height);

    [[nodiscard]] int getWidth() const { return width; }   /**< @brief Get the width of the window. */

    [[nodiscard]] int getHeight() const { return height; } /**< @brief Get the height of the window. */
    /**
     * @return HWND and HINSTANCE null in case of error.
     */
    [[nodiscard]] NativeHandle getHandle() const;
    void toggleFullscreen();
    void setRelativeMouse(bool value);
    /**
     * @brief Destructor of the Window class.
     * @details Destroys the SDL window and quits SDL to clean up resources when the Window object is destroyed.
     */
    ~Window();
     void pollEvents();
    void setKeyDownEvent(std::function<void(uint32_t keyCode)> callback) { keyDownEvent = (callback); }
    void setKeyUpEvent(std::function<void(uint32_t keyCode)> callback) { keyUpEvent = (callback); };
    void setWindowResizeEvent(std::function<void(int width, int height)> callback) { windowResizeEvent = (callback); }
    void setWindowQuitEvent(std::function<void()> callback) { windowQuitEvent = (callback); }
    void setMouseMoveEvent(std::function<void(float dx, float dy)> callback) { mouseMotionEvent = (callback); }
    void setKeyPressedEvent(std::function<void(uint32_t keyCode)> callback) { keyPressedEvent = (callback); }
private:
    SDL_Window* window; /**< @brief SDL window pointer. */
    void inicializeSDL(); /**< @brief Initializes SDL and sets the application metadata. */
    void createWindow(int width, int height); /**< @brief Creates the SDL window with the specified width and height. */
    bool fullscreen = false; /**< @brief Flag to indicate if the window is in fullscreen mode. */
    int width,height;
    std::function<void(uint32_t keyCode)> keyDownEvent;
    std::function<void(uint32_t keyCode)> keyUpEvent;
    std::function<void(int width, int height)> windowResizeEvent;
    std::function<void()> windowQuitEvent;
    std::function<void(float dx, float dy)> mouseMotionEvent;
    std::function<void(uint32_t keyCode)> keyPressedEvent;
};

#endif  