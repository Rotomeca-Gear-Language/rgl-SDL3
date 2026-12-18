/*
 * Couche fine entre RGL et SDL3 : une API de poignées entières et de valeurs simples.
 * Les pointeurs de SDL (fenêtres, moteurs de rendu) restent dans cette couche ; RGL ne voit que
 * des numéros (0 = invalide). Les événements se lisent par sondage : sdl3_poll() prend le suivant,
 * puis les fonctions sdl3_event_* en donnent le contenu.
 *
 * À appeler depuis un seul thread, celui qui a initialisé SDL.
 */
#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Types d'événements rendus par sdl3_poll(). */
#define SDL3_EVENT_NONE 0
#define SDL3_EVENT_QUIT 1
#define SDL3_EVENT_KEY_DOWN 2
#define SDL3_EVENT_KEY_UP 3
#define SDL3_EVENT_MOUSE_MOVE 4
#define SDL3_EVENT_MOUSE_DOWN 5
#define SDL3_EVENT_MOUSE_UP 6
#define SDL3_EVENT_MOUSE_WHEEL 7
#define SDL3_EVENT_WINDOW_RESIZED 8
#define SDL3_EVENT_OTHER 9
#define SDL3_EVENT_CLOSE_REQUESTED 10
#define SDL3_EVENT_GAMEPAD_ADDED 11
#define SDL3_EVENT_GAMEPAD_REMOVED 12
#define SDL3_EVENT_GAMEPAD_BUTTON_DOWN 13
#define SDL3_EVENT_GAMEPAD_BUTTON_UP 14
#define SDL3_EVENT_GAMEPAD_AXIS 15

/* Initialise la vidéo et, si le système le permet, les manettes : 1 si la vidéo est prête, 0 sinon (voir sdl3_error). */
int sdl3_init(void);
void sdl3_quit(void);
/* Le dernier message d'erreur de SDL. */
const char* sdl3_error(void);
/* La version de SDL, sous la forme majeur * 1000000 + mineur * 1000 + micro. */
int sdl3_version(void);

/* Fenêtres. */
uint32_t sdl3_window_create(const char* title, int width, int height, int resizable);
void sdl3_window_destroy(uint32_t window);
void sdl3_window_set_title(uint32_t window, const char* title);
int sdl3_window_width(uint32_t window);
int sdl3_window_height(uint32_t window);
/* Taille en pixels réels (peut différer de sdl3_window_width/height sur écran à forte densité). */
int sdl3_window_pixel_width(uint32_t window);
int sdl3_window_pixel_height(uint32_t window);

/*
 * Vulkan. Les poignées Vulkan (VkInstance, VkSurfaceKHR, VkPhysicalDevice) et l'adresse de
 * vkGetInstanceProcAddr traversent la frontière sous forme d'entiers 64 bits ; 0 = invalide.
 * Ordre : sdl3_vulkan_load, sdl3_window_create_vulkan, lecture des extensions, création de
 * l'instance côté Vulkan (volk), puis sdl3_vulkan_create_surface.
 */
/* Charge la bibliothèque Vulkan du système : 1 si c'est fait. À appeler avant tout le reste. */
int sdl3_vulkan_load(void);
void sdl3_vulkan_unload(void);
/* L'adresse de vkGetInstanceProcAddr, à donner à volk (volkInitializeCustom). 0 si non chargé. */
uint64_t sdl3_vulkan_proc_addr(void);
/* Comme sdl3_window_create, avec une fenêtre utilisable pour une surface Vulkan. */
uint32_t sdl3_window_create_vulkan(const char* title, int width, int height, int resizable);
/* Les extensions d'instance que SDL exige (VK_KHR_surface, VK_KHR_xlib_surface…). */
int sdl3_vulkan_extension_count(void);
const char* sdl3_vulkan_extension(int index);
/* Crée la surface d'une fenêtre ; 0 en cas d'échec (voir sdl3_error). */
uint64_t sdl3_vulkan_create_surface(uint32_t window, uint64_t instance);
void sdl3_vulkan_destroy_surface(uint64_t instance, uint64_t surface);
/* 1 si cette famille de files du périphérique peut présenter sur une fenêtre SDL. */
int sdl3_vulkan_presentation_support(uint64_t instance, uint64_t physical_device, uint32_t queue_family);

/* Rendu 2D. */
uint32_t sdl3_renderer_create(uint32_t window);
void sdl3_renderer_destroy(uint32_t renderer);
void sdl3_renderer_color(uint32_t renderer, int r, int g, int b, int a);
void sdl3_renderer_clear(uint32_t renderer);
void sdl3_renderer_rect(uint32_t renderer, double x, double y, double w, double h);
void sdl3_renderer_present(uint32_t renderer);

/* Événements : sdl3_poll() rend le type du suivant (0 s'il n'y en a plus). */
int sdl3_poll(void);
int sdl3_event_key(void);
int sdl3_event_repeat(void);
int sdl3_event_button(void);
double sdl3_event_x(void);
double sdl3_event_y(void);
double sdl3_event_dx(void);
double sdl3_event_dy(void);
double sdl3_event_wheel_x(void);
double sdl3_event_wheel_y(void);
int sdl3_event_width(void);
int sdl3_event_height(void);

/* Manettes. Une manette se désigne par son numéro d'instance SDL (celui des événements). */
/* Les valeurs de bouton et d'axe sont celles de SDL_GamepadButton et SDL_GamepadAxis. */
/* 1 si le sous-système des manettes a pu démarrer. */
int sdl3_gamepads_available(void);
int sdl3_gamepad_count(void);
uint32_t sdl3_gamepad_id_at(int index);
/* Ouvre une manette (à faire sur l'événement « ajoutée ») : 1 si c'est fait. */
int sdl3_gamepad_open(uint32_t id);
void sdl3_gamepad_close(uint32_t id);
const char* sdl3_gamepad_name(uint32_t id);
/* Valeur de SDL_GamepadType : 0 inconnue, 1 standard, 2 Xbox 360, 3 Xbox One, 4 PS3, 5 PS4, 6 PS5,
   7 Switch Pro, 8 Joy-Con gauche, 9 Joy-Con droit, 10 paire de Joy-Con, 11 GameCube, 12 Steam. */
int sdl3_gamepad_type(uint32_t id);
int sdl3_gamepad_button(uint32_t id, int button);
/* De -1 à 1 pour un stick, de 0 à 1 pour une gâchette. */
double sdl3_gamepad_axis(uint32_t id, int axis);
/* Valeur de SDL_GamepadButtonLabel : 1 A, 2 B, 3 X, 4 Y, 5 croix, 6 rond, 7 carré, 8 triangle. */
int sdl3_gamepad_button_label(uint32_t id, int button);
/* Fait vibrer la manette (intensités de 0 à 65535) : 1 si elle sait le faire. */
int sdl3_gamepad_rumble(uint32_t id, int low, int high, uint32_t milliseconds);

/* Contenu d'un événement de manette (sdl3_poll a rendu un SDL3_EVENT_GAMEPAD_*). */
uint32_t sdl3_event_gamepad(void);
int sdl3_event_gamepad_button(void);
int sdl3_event_gamepad_axis(void);
double sdl3_event_gamepad_value(void);

/* Temps. */
uint64_t sdl3_ticks(void);
void sdl3_delay(uint32_t milliseconds);

#ifdef __cplusplus
}
#endif
