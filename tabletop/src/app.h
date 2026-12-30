#ifndef APP_H
#define APP_H
#include <stdbool.h>
#include <stdint.h>

#define MAX_DICE 8      /* per die type */
#define MAX_PLAYERS 6
#define MAX_BUTTONS 16

typedef enum { SCREEN_HOME, SCREEN_PRESETS, SCREEN_CUSTOM, SCREEN_TIMER,
               SCREEN_DICE, SCREEN_ROLL, SCREEN_SCORE } screen_t;
typedef enum { TIMER_READY, TIMER_RUNNING, TIMER_PAUSED, TIMER_DONE } timer_state_t;

typedef struct { int x, y, w, h, action, arg; } button_t;

typedef struct {
    screen_t screen;
    /* timer */
    timer_state_t timer;
    uint32_t duration_ms, left_ms, last_ms;
    int custom_min, custom_sec;
    /* dice */
    int n6, n20;
    uint8_t roll6[MAX_DICE], roll20[MAX_DICE];
    int total;
    /* score */
    int players, selected, score[MAX_PLAYERS];
    bool confirm_reset;
    /* shake detector */
    int jolts;
    uint32_t first_jolt_ms, last_jolt_ms, shake_block_ms;
    /* environment */
    uint32_t (*random)(void);
    button_t buttons[MAX_BUTTONS];
    int button_count;
} app_t;

void app_init(app_t *a, uint32_t (*random)(void));
/* Call often with a millisecond clock. */
void app_tick(app_t *a, uint32_t now_ms);
/* One finger-down event (not repeated while held). Buttons come from the last app_draw. */
void app_tap(app_t *a, int x, int y, uint32_t now_ms);
/* Acceleration in g. */
void app_accel(app_t *a, float x, float y, float z, uint32_t now_ms);
void app_draw(app_t *a, uint16_t *fb);
/* True while the alarm should sound. */
bool app_alarm(const app_t *a);

#endif
