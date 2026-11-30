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

/* Initialise la vidéo : 1 si c'est fait, 0 sinon (voir sdl3_error). */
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

/* Temps. */
uint64_t sdl3_ticks(void);
void sdl3_delay(uint32_t milliseconds);

#ifdef __cplusplus
}
#endif
