#include "sdl3_shim.h"

#include <SDL3/SDL.h>

#define SLOTS 64

/* Les pointeurs de SDL, rangés par numéro (numéro = indice + 1, 0 est invalide). */
static void* windows[SLOTS];
static void* renderers[SLOTS];

/* L'événement en cours de lecture. */
static SDL_Event current;
static int has_event = 0;

static uint32_t store(void** table, void* pointer)
{
    if (!pointer) return 0;
    for (uint32_t i = 0; i < SLOTS; ++i)
    {
        if (!table[i])
        {
            table[i] = pointer;
            return i + 1;
        }
    }
    return 0;
}

static void* fetch(void** table, uint32_t handle)
{
    return handle >= 1 && handle <= SLOTS ? table[handle - 1] : NULL;
}

static void* release(void** table, uint32_t handle)
{
    void* pointer = fetch(table, handle);
    if (pointer) table[handle - 1] = NULL;
    return pointer;
}

int sdl3_init(void)
{
    return SDL_Init(SDL_INIT_VIDEO) ? 1 : 0;
}

void sdl3_quit(void)
{
    for (uint32_t i = 0; i < SLOTS; ++i)
    {
        if (renderers[i]) SDL_DestroyRenderer((SDL_Renderer*)renderers[i]);
        if (windows[i]) SDL_DestroyWindow((SDL_Window*)windows[i]);
        renderers[i] = NULL;
        windows[i] = NULL;
    }
    SDL_Quit();
}

const char* sdl3_error(void)
{
    return SDL_GetError();
}

int sdl3_version(void)
{
    return SDL_GetVersion();
}

uint32_t sdl3_window_create(const char* title, int width, int height, int resizable)
{
    SDL_Window* window = SDL_CreateWindow(title, width, height, resizable ? SDL_WINDOW_RESIZABLE : 0);
    uint32_t handle = store(windows, window);
    if (window && !handle) SDL_DestroyWindow(window);
    return handle;
}

void sdl3_window_destroy(uint32_t window)
{
    SDL_Window* pointer = (SDL_Window*)release(windows, window);
    if (pointer) SDL_DestroyWindow(pointer);
}

void sdl3_window_set_title(uint32_t window, const char* title)
{
    SDL_Window* pointer = (SDL_Window*)fetch(windows, window);
    if (pointer) SDL_SetWindowTitle(pointer, title);
}

int sdl3_window_width(uint32_t window)
{
    int width = 0, height = 0;
    SDL_Window* pointer = (SDL_Window*)fetch(windows, window);
    if (pointer) SDL_GetWindowSize(pointer, &width, &height);
    return width;
}

int sdl3_window_height(uint32_t window)
{
    int width = 0, height = 0;
    SDL_Window* pointer = (SDL_Window*)fetch(windows, window);
    if (pointer) SDL_GetWindowSize(pointer, &width, &height);
    return height;
}

uint32_t sdl3_renderer_create(uint32_t window)
{
    SDL_Window* pointer = (SDL_Window*)fetch(windows, window);
    if (!pointer) return 0;
    SDL_Renderer* renderer = SDL_CreateRenderer(pointer, NULL);
    uint32_t handle = store(renderers, renderer);
    if (renderer && !handle) SDL_DestroyRenderer(renderer);
    return handle;
}

void sdl3_renderer_destroy(uint32_t renderer)
{
    SDL_Renderer* pointer = (SDL_Renderer*)release(renderers, renderer);
    if (pointer) SDL_DestroyRenderer(pointer);
}

void sdl3_renderer_color(uint32_t renderer, int r, int g, int b, int a)
{
    SDL_Renderer* pointer = (SDL_Renderer*)fetch(renderers, renderer);
    if (pointer) SDL_SetRenderDrawColor(pointer, (Uint8)r, (Uint8)g, (Uint8)b, (Uint8)a);
}

void sdl3_renderer_clear(uint32_t renderer)
{
    SDL_Renderer* pointer = (SDL_Renderer*)fetch(renderers, renderer);
    if (pointer) SDL_RenderClear(pointer);
}

void sdl3_renderer_rect(uint32_t renderer, double x, double y, double w, double h)
{
    SDL_Renderer* pointer = (SDL_Renderer*)fetch(renderers, renderer);
    if (!pointer) return;
    SDL_FRect rect = { (float)x, (float)y, (float)w, (float)h };
    SDL_RenderFillRect(pointer, &rect);
}

void sdl3_renderer_present(uint32_t renderer)
{
    SDL_Renderer* pointer = (SDL_Renderer*)fetch(renderers, renderer);
    if (pointer) SDL_RenderPresent(pointer);
}

int sdl3_poll(void)
{
    has_event = SDL_PollEvent(&current) ? 1 : 0;
    if (!has_event) return SDL3_EVENT_NONE;

    switch (current.type)
    {
    case SDL_EVENT_QUIT: return SDL3_EVENT_QUIT;
    case SDL_EVENT_KEY_DOWN: return SDL3_EVENT_KEY_DOWN;
    case SDL_EVENT_KEY_UP: return SDL3_EVENT_KEY_UP;
    case SDL_EVENT_MOUSE_MOTION: return SDL3_EVENT_MOUSE_MOVE;
    case SDL_EVENT_MOUSE_BUTTON_DOWN: return SDL3_EVENT_MOUSE_DOWN;
    case SDL_EVENT_MOUSE_BUTTON_UP: return SDL3_EVENT_MOUSE_UP;
    case SDL_EVENT_MOUSE_WHEEL: return SDL3_EVENT_MOUSE_WHEEL;
    case SDL_EVENT_WINDOW_RESIZED: return SDL3_EVENT_WINDOW_RESIZED;
    case SDL_EVENT_WINDOW_CLOSE_REQUESTED: return SDL3_EVENT_CLOSE_REQUESTED;
    default: return SDL3_EVENT_OTHER;
    }
}

int sdl3_event_key(void)
{
    if (!has_event) return 0;
    return current.type == SDL_EVENT_KEY_DOWN || current.type == SDL_EVENT_KEY_UP ? (int)current.key.scancode : 0;
}

int sdl3_event_repeat(void)
{
    if (!has_event) return 0;
    return (current.type == SDL_EVENT_KEY_DOWN || current.type == SDL_EVENT_KEY_UP) && current.key.repeat ? 1 : 0;
}

int sdl3_event_button(void)
{
    if (!has_event) return 0;
    return current.type == SDL_EVENT_MOUSE_BUTTON_DOWN || current.type == SDL_EVENT_MOUSE_BUTTON_UP ? (int)current.button.button : 0;
}

double sdl3_event_x(void)
{
    if (!has_event) return 0.0;
    if (current.type == SDL_EVENT_MOUSE_MOTION) return current.motion.x;
    if (current.type == SDL_EVENT_MOUSE_BUTTON_DOWN || current.type == SDL_EVENT_MOUSE_BUTTON_UP) return current.button.x;
    return 0.0;
}

double sdl3_event_y(void)
{
    if (!has_event) return 0.0;
    if (current.type == SDL_EVENT_MOUSE_MOTION) return current.motion.y;
    if (current.type == SDL_EVENT_MOUSE_BUTTON_DOWN || current.type == SDL_EVENT_MOUSE_BUTTON_UP) return current.button.y;
    return 0.0;
}

double sdl3_event_dx(void)
{
    return has_event && current.type == SDL_EVENT_MOUSE_MOTION ? current.motion.xrel : 0.0;
}

double sdl3_event_dy(void)
{
    return has_event && current.type == SDL_EVENT_MOUSE_MOTION ? current.motion.yrel : 0.0;
}

double sdl3_event_wheel_x(void)
{
    return has_event && current.type == SDL_EVENT_MOUSE_WHEEL ? current.wheel.x : 0.0;
}

double sdl3_event_wheel_y(void)
{
    return has_event && current.type == SDL_EVENT_MOUSE_WHEEL ? current.wheel.y : 0.0;
}

int sdl3_event_width(void)
{
    return has_event && current.type == SDL_EVENT_WINDOW_RESIZED ? (int)current.window.data1 : 0;
}

int sdl3_event_height(void)
{
    return has_event && current.type == SDL_EVENT_WINDOW_RESIZED ? (int)current.window.data2 : 0;
}

uint64_t sdl3_ticks(void)
{
    return SDL_GetTicks();
}

void sdl3_delay(uint32_t milliseconds)
{
    SDL_Delay(milliseconds);
}
