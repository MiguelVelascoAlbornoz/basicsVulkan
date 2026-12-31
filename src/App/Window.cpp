/**
 * @file Window.cpp
 * @brief Window class implementation.
 * @author Miguel Velasco
 */
#include "Window.h"
#include <iostream>
#include <SDL3/SDL.h>
#include <imGUI/imgui_impl_sdl3.h>

namespace {
    uint32_t toKeyCode(SDL_Keycode k)
    {
        auto special = [](Key key) { return static_cast<uint32_t>(key); };

        // SDL numera F1..F12 de forma consecutiva
        if (k >= SDLK_F1 && k <= SDLK_F12) return special(Key::F1) + (k - SDLK_F1);

        switch (k) {
        case SDLK_ESCAPE: return special(Key::ESCAPE);
        case SDLK_LSHIFT: return special(Key::LSHIFT);
        default:          return k < 0x110000 ? k : 0;   // carácter, o 0 si no se soporta
        }
    }
}
constexpr bool isAlphaNumeric(uint32_t k)
{
    return (k >= 'a' && k <= 'z') || (k >= '0' && k <= '9');
}
void Window::toggleFullscreen()
{
    if (fullscreen) {
        width /= DEFAULT_REDUCTION_FACTOR;
        height /= DEFAULT_REDUCTION_FACTOR;
        SDL_SetWindowFullscreen(window, false);
        SDL_SetWindowSize(window, width, height);
        SDL_SetWindowPosition(window,
                      SDL_WINDOWPOS_CENTERED,
                      SDL_WINDOWPOS_CENTERED);
    } else {
        SDL_DisplayID display = SDL_GetPrimaryDisplay();
        const SDL_DisplayMode* mode = SDL_GetCurrentDisplayMode(display);
        width = mode->w;
        height = mode->h;
   
        SDL_SetWindowFullscreen(window, true);
        SDL_SyncWindow(window);
    }
    
    fullscreen = (SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN) != 0;
}

void Window::setRelativeMouse(bool value)
{
    SDL_SetWindowRelativeMouseMode(window, value);
}

void Window::inicializeSDL()
{
    SDL_SetAppMetadata(PROJECT_NAME, PROJECT_VERSION, "com.example.renderer-clear");
  
    /**< Initialize SDL. */
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        throw std::runtime_error("SDL init error: "+ std::string(SDL_GetError()));
    }


}

Window::Window(){
    inicializeSDL();

    SDL_DisplayID display = SDL_GetPrimaryDisplay();

    const SDL_DisplayMode* mode = SDL_GetCurrentDisplayMode(display);

    width = mode->w;
    height = mode->h;
    fullscreen = false;
    if (!fullscreen) {
        width /= DEFAULT_REDUCTION_FACTOR;
        height /= DEFAULT_REDUCTION_FACTOR;
    }
    createWindow(width, height);
}
Window::Window(const int width, const int height) {
    if (width <= 0 || height <= 0) { throw std::invalid_argument("Window width and height must be greater than 0"); }
    inicializeSDL();
    createWindow(width, height);

}
void Window::createWindow(int width, int height) {


    /**< Create window and renderer. */
    SDL_WindowFlags flags = SDL_WINDOW_VULKAN;

    if (fullscreen) {
        flags = flags | SDL_WINDOW_FULLSCREEN;
    }
    window = SDL_CreateWindow(PROJECT_NAME, width, height,  flags);

    if (!window) {
        throw std::runtime_error("Window creation error: "+ std::string(SDL_GetError()));
    }

    #ifdef _DEBUG
    std::cout << "Window created successfully." << std::endl;

    #endif

    ImGui_ImplSDL3_InitForVulkan(window);
}
Window::~Window()
{
    SDL_DestroyWindow(window);
    SDL_Quit(); 
}

void Window::pollEvents()
{
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        if (!isAlphaNumeric(e.key.key)) { e.key.key = toKeyCode(e.key.key); }
        if (e.type == SDL_EVENT_QUIT )
        {
            windowQuitEvent();
        } else if (e.type == SDL_EVENT_KEY_DOWN)
        {
            keyDownEvent(e.key.key);
            if (!e.key.repeat)
            {
                keyPressedEvent(e.key.key);
            }
        } else if (e.type == SDL_EVENT_KEY_UP)
        {
            keyUpEvent(e.key.key);
        } else if (e.type == SDL_EVENT_WINDOW_RESIZED)
        {
            windowResizeEvent(e.window.data1, e.window.data2);
        } else if (e.type == SDL_EVENT_MOUSE_MOTION)
        {
            mouseMotionEvent(e.motion.xrel, e.motion.yrel);
        }

    }
}

NativeHandle Window::getHandle() const
{
    NativeHandle handle{};

    const SDL_PropertiesID props = SDL_GetWindowProperties(window);
    if (props == 0) {
        return handle;
    }

#if defined(_WIN32)
    handle.hwnd = SDL_GetPointerProperty(props, SDL_PROP_WINDOW_WIN32_HWND_POINTER, nullptr);
    handle.hinstance = SDL_GetPointerProperty(props, SDL_PROP_WINDOW_WIN32_INSTANCE_POINTER, nullptr);
#endif

    return handle;
}
