#include "sdl3_shim.h"

#include <SDL3/SDL.h>
#include <SDL3/SDL_vulkan.h>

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

static int gamepads_ready = 0;

int sdl3_init(void)
{
    if (!SDL_Init(SDL_INIT_VIDEO)) return 0;
    /* Les manettes sont facultatives : leur échec ne doit pas empêcher d'ouvrir une fenêtre. */
    gamepads_ready = SDL_InitSubSystem(SDL_INIT_GAMEPAD) ? 1 : 0;
    return 1;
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
    gamepads_ready = 0;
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

static uint32_t create_window(const char* title, int width, int height, SDL_WindowFlags flags)
{
    SDL_Window* window = SDL_CreateWindow(title, width, height, flags);
    uint32_t handle = store(windows, window);
    if (window && !handle) SDL_DestroyWindow(window);
    return handle;
}

uint32_t sdl3_window_create(const char* title, int width, int height, int resizable)
{
    return create_window(title, width, height, resizable ? SDL_WINDOW_RESIZABLE : 0);
}

uint32_t sdl3_window_create_vulkan(const char* title, int width, int height, int resizable)
{
    return create_window(title, width, height, SDL_WINDOW_VULKAN | (resizable ? SDL_WINDOW_RESIZABLE : 0));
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

int sdl3_window_pixel_width(uint32_t window)
{
    int width = 0, height = 0;
    SDL_Window* pointer = (SDL_Window*)fetch(windows, window);
    if (pointer) SDL_GetWindowSizeInPixels(pointer, &width, &height);
    return width;
}

int sdl3_window_pixel_height(uint32_t window)
{
    int width = 0, height = 0;
    SDL_Window* pointer = (SDL_Window*)fetch(windows, window);
    if (pointer) SDL_GetWindowSizeInPixels(pointer, &width, &height);
    return height;
}

int sdl3_vulkan_load(void)
{
    return SDL_Vulkan_LoadLibrary(NULL) ? 1 : 0;
}

void sdl3_vulkan_unload(void)
{
    SDL_Vulkan_UnloadLibrary();
}

uint64_t sdl3_vulkan_proc_addr(void)
{
    return (uint64_t)(uintptr_t)SDL_Vulkan_GetVkGetInstanceProcAddr();
}

int sdl3_vulkan_extension_count(void)
{
    Uint32 count = 0;
    return SDL_Vulkan_GetInstanceExtensions(&count) ? (int)count : 0;
}

const char* sdl3_vulkan_extension(int index)
{
    Uint32 count = 0;
    const char* const* names = SDL_Vulkan_GetInstanceExtensions(&count);
    return names && index >= 0 && (Uint32)index < count ? names[index] : "";
}

uint64_t sdl3_vulkan_create_surface(uint32_t window, uint64_t instance)
{
    SDL_Window* pointer = (SDL_Window*)fetch(windows, window);
    VkSurfaceKHR surface = (VkSurfaceKHR)0;
    if (!pointer || !instance) return 0;
    if (!SDL_Vulkan_CreateSurface(pointer, (VkInstance)(uintptr_t)instance, NULL, &surface)) return 0;
    return (uint64_t)(uintptr_t)surface;
}

void sdl3_vulkan_destroy_surface(uint64_t instance, uint64_t surface)
{
    if (instance && surface)
        SDL_Vulkan_DestroySurface((VkInstance)(uintptr_t)instance, (VkSurfaceKHR)(uintptr_t)surface, NULL);
}

int sdl3_vulkan_presentation_support(uint64_t instance, uint64_t physical_device, uint32_t queue_family)
{
    if (!instance || !physical_device) return 0;
    return SDL_Vulkan_GetPresentationSupport((VkInstance)(uintptr_t)instance,
        (VkPhysicalDevice)(uintptr_t)physical_device, queue_family) ? 1 : 0;
}

int sdl3_gamepads_available(void)
{
    return gamepads_ready;
}

#define MAX_GAMEPADS 16

int sdl3_gamepad_count(void)
{
    int count = 0;
    if (!gamepads_ready) return 0;
    SDL_JoystickID* ids = SDL_GetGamepads(&count);
    SDL_free(ids);
    return count;
}

uint32_t sdl3_gamepad_id_at(int index)
{
    int count = 0;
    uint32_t id = 0;
    if (!gamepads_ready) return 0;
    SDL_JoystickID* ids = SDL_GetGamepads(&count);
    if (ids && index >= 0 && index < count) id = (uint32_t)ids[index];
    SDL_free(ids);
    return id;
}

int sdl3_gamepad_open(uint32_t id)
{
    if (!gamepads_ready) return 0;
    return SDL_OpenGamepad((SDL_JoystickID)id) ? 1 : 0;
}

void sdl3_gamepad_close(uint32_t id)
{
    SDL_Gamepad* pad = SDL_GetGamepadFromID((SDL_JoystickID)id);
    if (pad) SDL_CloseGamepad(pad);
}

const char* sdl3_gamepad_name(uint32_t id)
{
    const char* name = SDL_GetGamepadNameForID((SDL_JoystickID)id);
    return name ? name : "";
}

int sdl3_gamepad_type(uint32_t id)
{
    return (int)SDL_GetGamepadTypeForID((SDL_JoystickID)id);
}

int sdl3_gamepad_button(uint32_t id, int button)
{
    SDL_Gamepad* pad = SDL_GetGamepadFromID((SDL_JoystickID)id);
    return pad && SDL_GetGamepadButton(pad, (SDL_GamepadButton)button) ? 1 : 0;
}

static double normalize_axis(Sint16 value)
{
    double v = value / 32767.0;
    return v < -1.0 ? -1.0 : v;
}

double sdl3_gamepad_axis(uint32_t id, int axis)
{
    SDL_Gamepad* pad = SDL_GetGamepadFromID((SDL_JoystickID)id);
    return pad ? normalize_axis(SDL_GetGamepadAxis(pad, (SDL_GamepadAxis)axis)) : 0.0;
}

int sdl3_gamepad_button_label(uint32_t id, int button)
{
    SDL_Gamepad* pad = SDL_GetGamepadFromID((SDL_JoystickID)id);
    return pad ? (int)SDL_GetGamepadButtonLabel(pad, (SDL_GamepadButton)button) : 0;
}

int sdl3_gamepad_rumble(uint32_t id, int low, int high, uint32_t milliseconds)
{
    SDL_Gamepad* pad = SDL_GetGamepadFromID((SDL_JoystickID)id);
    if (!pad) return 0;
    low = low < 0 ? 0 : low > 65535 ? 65535 : low;
    high = high < 0 ? 0 : high > 65535 ? 65535 : high;
    return SDL_RumbleGamepad(pad, (Uint16)low, (Uint16)high, milliseconds) ? 1 : 0;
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
    case SDL_EVENT_GAMEPAD_ADDED: return SDL3_EVENT_GAMEPAD_ADDED;
    case SDL_EVENT_GAMEPAD_REMOVED: return SDL3_EVENT_GAMEPAD_REMOVED;
    case SDL_EVENT_GAMEPAD_BUTTON_DOWN: return SDL3_EVENT_GAMEPAD_BUTTON_DOWN;
    case SDL_EVENT_GAMEPAD_BUTTON_UP: return SDL3_EVENT_GAMEPAD_BUTTON_UP;
    case SDL_EVENT_GAMEPAD_AXIS_MOTION: return SDL3_EVENT_GAMEPAD_AXIS;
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

uint32_t sdl3_event_gamepad(void)
{
    if (!has_event) return 0;
    switch (current.type)
    {
    case SDL_EVENT_GAMEPAD_ADDED:
    case SDL_EVENT_GAMEPAD_REMOVED:
        return (uint32_t)current.gdevice.which;
    case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
    case SDL_EVENT_GAMEPAD_BUTTON_UP:
        return (uint32_t)current.gbutton.which;
    case SDL_EVENT_GAMEPAD_AXIS_MOTION:
        return (uint32_t)current.gaxis.which;
    default:
        return 0;
    }
}

int sdl3_event_gamepad_button(void)
{
    if (!has_event) return 0;
    return current.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN || current.type == SDL_EVENT_GAMEPAD_BUTTON_UP ? (int)current.gbutton.button : 0;
}

int sdl3_event_gamepad_axis(void)
{
    return has_event && current.type == SDL_EVENT_GAMEPAD_AXIS_MOTION ? (int)current.gaxis.axis : 0;
}

double sdl3_event_gamepad_value(void)
{
    return has_event && current.type == SDL_EVENT_GAMEPAD_AXIS_MOTION ? normalize_axis(current.gaxis.value) : 0.0;
}

uint64_t sdl3_ticks(void)
{
    return SDL_GetTicks();
}

void sdl3_delay(uint32_t milliseconds)
{
    SDL_Delay(milliseconds);
}
