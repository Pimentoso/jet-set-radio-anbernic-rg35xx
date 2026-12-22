/* KNULLI supplies the Mali framebuffer backend in its system SDL2. */
#ifndef JSR_KNULLI_SDL2_H
#define JSR_KNULLI_SDL2_H
#include <SDL2/SDL.h>
#include <stdbool.h>
#include <time.h>

typedef SDL_mutex SDL_Mutex;
typedef SDL_GameController SDL_Gamepad;
typedef SDL_GameControllerButton SDL_GamepadButton;
#define SDL_INIT_GAMEPAD SDL_INIT_GAMECONTROLLER
#define SDL_GamepadConnected SDL_GameControllerGetAttached
#define SDL_CloseGamepad SDL_GameControllerClose
#define SDL_GetGamepadButton SDL_GameControllerGetButton
#define SDL_GetGamepadAxis SDL_GameControllerGetAxis
#define SDL_RumbleGamepad SDL_GameControllerRumble
#define SDL_GAMEPAD_BUTTON_SOUTH SDL_CONTROLLER_BUTTON_A
#define SDL_GAMEPAD_BUTTON_EAST SDL_CONTROLLER_BUTTON_B
#define SDL_GAMEPAD_BUTTON_WEST SDL_CONTROLLER_BUTTON_X
#define SDL_GAMEPAD_BUTTON_NORTH SDL_CONTROLLER_BUTTON_Y
#define SDL_GAMEPAD_BUTTON_START SDL_CONTROLLER_BUTTON_START
#define SDL_GAMEPAD_BUTTON_DPAD_UP SDL_CONTROLLER_BUTTON_DPAD_UP
#define SDL_GAMEPAD_BUTTON_DPAD_DOWN SDL_CONTROLLER_BUTTON_DPAD_DOWN
#define SDL_GAMEPAD_BUTTON_DPAD_LEFT SDL_CONTROLLER_BUTTON_DPAD_LEFT
#define SDL_GAMEPAD_BUTTON_DPAD_RIGHT SDL_CONTROLLER_BUTTON_DPAD_RIGHT
#define SDL_GAMEPAD_BUTTON_LEFT_SHOULDER SDL_CONTROLLER_BUTTON_LEFTSHOULDER
#define SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER SDL_CONTROLLER_BUTTON_RIGHTSHOULDER
#define SDL_GAMEPAD_AXIS_LEFTX SDL_CONTROLLER_AXIS_LEFTX
#define SDL_GAMEPAD_AXIS_LEFTY SDL_CONTROLLER_AXIS_LEFTY
#define SDL_GAMEPAD_AXIS_LEFT_TRIGGER SDL_CONTROLLER_AXIS_TRIGGERLEFT
#define SDL_GAMEPAD_AXIS_RIGHT_TRIGGER SDL_CONTROLLER_AXIS_TRIGGERRIGHT
#define SDL_EVENT_KEY_DOWN SDL_KEYDOWN
#define SDL_EVENT_QUIT SDL_QUIT

static inline Uint64 SDL_GetTicksNS(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (Uint64)t.tv_sec * 1000000000 + t.tv_nsec;
}

static inline void SDL_DelayNS(Uint64 ns)
{
    struct timespec delay = {ns / 1000000000, ns % 1000000000};
    nanosleep(&delay, NULL);
}

static inline SDL_Window *knulli_window(const char *title, int w, int h)
{
    return SDL_CreateWindow(title, 0, 0, w, h, SDL_WINDOW_OPENGL | SDL_WINDOW_FULLSCREEN);
}

/* SDL2 returns zero for success. SDL3 returns true. */
#define SDL_Init(flags) (SDL_Init(flags) == 0)
#define SDL_InitSubSystem(flags) (SDL_InitSubSystem(flags) == 0)
#define SDL_GL_SetAttribute(key, value) (SDL_GL_SetAttribute(key, value) == 0)
#define SDL_CreateWindow(title, w, h, flags) knulli_window(title, w, h)
#define SDL_GetWindowSizeInPixels(window, w, h) (SDL_GL_GetDrawableSize(window, w, h), true)
#define SDL_GL_SwapWindow(window) (SDL_GL_SwapWindow(window), true)
#define SDL_GL_DestroyContext SDL_GL_DeleteContext
#endif
