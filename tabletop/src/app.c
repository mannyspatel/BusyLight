#include "app.h"
#include "gfx.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

#define BG     RGB(12, 14, 22)
#define PANEL  RGB(42, 48, 68)
#define ACCENT RGB(40, 110, 220)
#define GOOD   RGB(30, 150, 80)
#define WARN   RGB(220, 140, 20)
#define BAD    RGB(200, 50, 50)
#define WHITE  RGB(255, 255, 255)
#define GREY   RGB(140, 148, 170)

/* A shake is JOLTS spikes above JOLT_G within WINDOW_MS. A single table bump is not enough. */
#define JOLT_G      1.8f
#define JOLTS       3
#define WINDOW_MS   1000
#define JOLT_GAP_MS 90
#define COOLDOWN_MS 1500

enum { A_GOTO, A_PRESET, A_MIN, A_SEC, A_SET_CUSTOM, A_TOGGLE, A_RESET, A_D6, A_D20,
       A_ROLL, A_SELECT, A_ADD, A_PLAYERS, A_ASK_RESET, A_DO_RESET };

static const int PRESETS_S[] = {60, 5 * 60, 15 * 60, 30 * 60, 60 * 60};

void app_init(app_t *a, uint32_t (*random)(void)) {
    memset(a, 0, sizeof *a);
    a->random = random;
    a->custom_min = 2;
    a->n6 = 2;
    a->players = 4;
}

static void set_timer(app_t *a, int seconds) {
    a->duration_ms = a->left_ms = (uint32_t)seconds * 1000u;
    a->timer = TIMER_READY;
    a->screen = SCREEN_TIMER;
}

static void reset_timer(app_t *a) {
    a->left_ms = a->duration_ms;
    a->timer = TIMER_READY;
}

/* Uniform 1..sides; rejects the values that would bias the modulo. */
static int roll_die(app_t *a, uint32_t sides) {
    uint32_t limit = UINT32_MAX - UINT32_MAX % sides, r;
    do r = a->random(); while (r >= limit);
    return (int)(r % sides) + 1;
}

static void roll(app_t *a) {
    if (!a->n6 && !a->n20) return;
    a->total = 0;
    for (int i = 0; i < a->n6; i++) a->total += a->roll6[i] = (uint8_t)roll_die(a, 6);
    for (int i = 0; i < a->n20; i++) a->total += a->roll20[i] = (uint8_t)roll_die(a, 20);
    a->screen = SCREEN_ROLL;
}

static int clampi(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }

void app_tick(app_t *a, uint32_t now) {
    uint32_t dt = now - a->last_ms; /* unsigned: safe across clock wrap */
    a->last_ms = now;
    if (a->timer != TIMER_RUNNING) return;
    if (dt >= a->left_ms) { a->left_ms = 0; a->timer = TIMER_DONE; a->screen = SCREEN_TIMER; }
    else a->left_ms -= dt;
}

static void act(app_t *a, int action, int arg) {
    if (action != A_ASK_RESET) a->confirm_reset = false;
    switch (action) {
    case A_GOTO: a->screen = (screen_t)arg; break;
    case A_PRESET: set_timer(a, arg); break;
    case A_MIN: a->custom_min = clampi(a->custom_min + arg, 0, 180); break;
    case A_SEC: a->custom_sec = (a->custom_sec + arg + 60) % 60; break;
    case A_SET_CUSTOM:
        if (a->custom_min || a->custom_sec) set_timer(a, a->custom_min * 60 + a->custom_sec);
        break;
    case A_TOGGLE:
        if (a->timer == TIMER_DONE) reset_timer(a);
        else a->timer = a->timer == TIMER_RUNNING ? TIMER_PAUSED : TIMER_RUNNING;
        break;
    case A_RESET: reset_timer(a); break;
    case A_D6: a->n6 = clampi(a->n6 + arg, 0, MAX_DICE); break;
    case A_D20: a->n20 = clampi(a->n20 + arg, 0, MAX_DICE); break;
    case A_ROLL: roll(a); break;
    case A_SELECT: a->selected = arg; break;
    case A_ADD: a->score[a->selected] = clampi(a->score[a->selected] + arg, -999, 9999); break;
    case A_PLAYERS:
        a->players = a->players >= MAX_PLAYERS ? 2 : a->players + 1;
        a->selected = 0;
        break;
    case A_ASK_RESET: a->confirm_reset = true; break;
    case A_DO_RESET: memset(a->score, 0, sizeof a->score); break;
    }
}

void app_tap(app_t *a, int x, int y, uint32_t now) {
    app_tick(a, now);
    for (int i = 0; i < a->button_count; i++) {
        const button_t *b = &a->buttons[i];
        if (x >= b->x && x < b->x + b->w && y >= b->y && y < b->y + b->h) {
            act(a, b->action, b->arg);
            a->button_count = 0; /* stale until redrawn */
            return;
        }
    }
}

void app_accel(app_t *a, float x, float y, float z, uint32_t now) {
    if (sqrtf(x * x + y * y + z * z) < JOLT_G) return;
    if (a->shake_block_ms && now - a->shake_block_ms < COOLDOWN_MS) return;
    if (a->jolts && now - a->last_jolt_ms < JOLT_GAP_MS) return;
    if (!a->jolts || now - a->first_jolt_ms > WINDOW_MS) { a->jolts = 0; a->first_jolt_ms = now; }
    a->last_jolt_ms = now;
    if (++a->jolts < JOLTS) return;
    a->jolts = 0;
    a->shake_block_ms = now;
    app_tick(a, now);
    /* Shake resets the timer, or rolls on the dice screens. Scores are never shaken away. */
    if (a->screen == SCREEN_TIMER) reset_timer(a);
    else if (a->screen == SCREEN_DICE || a->screen == SCREEN_ROLL) roll(a);
}

bool app_alarm(const app_t *a) { return a->timer == TIMER_DONE; }

/* ---- drawing ---- */

static void button(app_t *a, int x, int y, int w, int h, const char *label, int scale,
                   uint16_t color, int action, int arg) {
    gfx_round_rect(x, y, w, h, 12, color);
    gfx_text(x + w / 2, y + h / 2, label, scale, WHITE);
    if (a->button_count < MAX_BUTTONS)
        a->buttons[a->button_count++] = (button_t){x, y, w, h, action, arg};
}

static void back(app_t *a, const char *label, screen_t to) {
    button(a, 130, 14, 100, 40, label, 2, PANEL, A_GOTO, to);
}

static void clock_text(char *out, size_t n, uint32_t ms) {
    unsigned s = (ms + 999) / 1000;
    snprintf(out, n, "%u:%02u", s / 60, s % 60);
}

static void draw_home(app_t *a) {
    gfx_text(180, 45, "TABLETOP", 3, GREY);
    button(a, 70, 80, 220, 64, "TIMER", 4, ACCENT, A_GOTO, SCREEN_PRESETS);
    button(a, 70, 158, 220, 64, "DICE", 4, GOOD, A_GOTO, SCREEN_DICE);
    button(a, 70, 236, 220, 64, "SCORE", 4, WARN, A_GOTO, SCREEN_SCORE);
}

static void draw_presets(app_t *a) {
    static const char *const names[] = {"60S", "5M", "15M", "30M", "60M"};
    back(a, "MENU", SCREEN_HOME);
    for (int i = 0; i < 5; i++)
        button(a, 60 + (i % 2) * 124, 72 + (i / 2) * 72, 116, 62, names[i], 3, ACCENT,
               A_PRESET, PRESETS_S[i]);
    button(a, 184, 216, 116, 62, "CUSTOM", 2, PANEL, A_GOTO, SCREEN_CUSTOM);
    if (a->timer == TIMER_RUNNING || a->timer == TIMER_PAUSED)
        button(a, 110, 290, 140, 40, "CURRENT", 2, GOOD, A_GOTO, SCREEN_TIMER);
}

static void draw_custom(app_t *a) {
    char buf[16];
    back(a, "BACK", SCREEN_PRESETS);
    gfx_text(105, 80, "MIN", 2, GREY);
    gfx_text(255, 80, "SEC", 2, GREY);
    button(a, 50, 96, 52, 50, "+1", 3, PANEL, A_MIN, 1);
    button(a, 108, 96, 62, 50, "+10", 3, PANEL, A_MIN, 10);
    button(a, 210, 96, 90, 50, "+5", 3, PANEL, A_SEC, 5);
    snprintf(buf, sizeof buf, "%d:%02d", a->custom_min, a->custom_sec);
    gfx_text(180, 180, buf, 7, WHITE);
    button(a, 50, 214, 52, 50, "-1", 3, PANEL, A_MIN, -1);
    button(a, 108, 214, 62, 50, "-10", 3, PANEL, A_MIN, -10);
    button(a, 210, 214, 90, 50, "-5", 3, PANEL, A_SEC, -5);
    button(a, 110, 280, 140, 48, "SET", 3, GOOD, A_SET_CUSTOM, 0);
}

static void draw_timer(app_t *a) {
    char buf[16];
    bool done = a->timer == TIMER_DONE;
    if (done && (a->last_ms / 400) % 2) gfx_fill(BAD);
    int permille = a->duration_ms ? (int)((uint64_t)a->left_ms * 1000 / a->duration_ms) : 0;
    uint16_t ring = permille > 250 ? GOOD : permille > 100 ? WARN : BAD;
    gfx_arc(178, 166, done ? 1000 : permille, done ? BAD : ring);
    back(a, "MENU", SCREEN_PRESETS);
    clock_text(buf, sizeof buf, a->left_ms);
    gfx_text(180, 150, buf, strlen(buf) > 5 ? 7 : 8, WHITE);
    gfx_text(180, 198, done ? "TIME IS UP!" : "SHAKE TO RESET", 2, done ? WHITE : GREY);
    const char *go = done ? "OK" : a->timer == TIMER_RUNNING ? "PAUSE" : "START";
    button(a, 90, 222, 180, 60, go, 4, a->timer == TIMER_RUNNING ? WARN : GOOD, A_TOGGLE, 0);
    button(a, 130, 292, 100, 38, "RESET", 2, PANEL, A_RESET, 0);
}

static void draw_dice(app_t *a) {
    char buf[16];
    back(a, "MENU", SCREEN_HOME);
    for (int i = 0; i < 2; i++) {
        int y = 82 + i * 84, n = i ? a->n20 : a->n6, action = i ? A_D20 : A_D6;
        button(a, 50, y, 64, 64, "-", 4, PANEL, action, -1);
        snprintf(buf, sizeof buf, "%dD%d", n, i ? 20 : 6);
        gfx_text(180, y + 32, buf, 5, n ? WHITE : GREY);
        button(a, 246, y, 64, 64, "+", 4, PANEL, action, 1);
    }
    button(a, 90, 258, 180, 60, "ROLL", 4, a->n6 || a->n20 ? GOOD : PANEL, A_ROLL, 0);
}

static void draw_row(int y, const uint8_t *v, int n, uint16_t color) {
    char buf[8];
    int per = n > 4 ? 4 : n;
    for (int i = 0; i < n; i++) {
        int row = i / 4, cols = row ? n - 4 : per;
        int x = 180 - cols * 30 + (i % 4) * 60 + 3;
        gfx_round_rect(x, y + row * 44, 54, 40, 8, color);
        snprintf(buf, sizeof buf, "%d", v[i]);
        gfx_text(x + 27, y + row * 44 + 20, buf, 3, WHITE);
    }
}

static void draw_roll(app_t *a) {
    char buf[16];
    back(a, "BACK", SCREEN_DICE);
    snprintf(buf, sizeof buf, "%d", a->total);
    gfx_text(180, 92, buf, 7, WHITE);
    /* d6 are green, d20 are blue; rows of four. */
    int y = 126, rows6 = (a->n6 + 3) / 4;
    draw_row(y, a->roll6, a->n6, GOOD);
    draw_row(y + rows6 * 44, a->roll20, a->n20, ACCENT);
    /* With four rows of dice the button has to sit lower and smaller. */
    button(a, 120, 308, 120, 36, "REROLL", 2, PANEL, A_ROLL, 0);
}

static void draw_score(app_t *a) {
    char buf[16];
    back(a, "MENU", SCREEN_HOME);
    for (int i = 0; i < a->players; i++) {
        int cols = a->players > 4 ? 3 : 2, w = cols == 3 ? 88 : 110;
        int x = 180 - (cols * (w + 6) - 6) / 2 + (i % cols) * (w + 6);
        int y = 64 + (i / cols) * 70;
        gfx_round_rect(x, y, w, 64, 10, i == a->selected ? ACCENT : PANEL);
        snprintf(buf, sizeof buf, "P%d", i + 1);
        gfx_text(x + w / 2, y + 14, buf, 2, i == a->selected ? WHITE : GREY);
        snprintf(buf, sizeof buf, "%d", a->score[i]);
        gfx_text(x + w / 2, y + 42, buf, 4, WHITE);
        a->buttons[a->button_count++] = (button_t){x, y, w, 64, A_SELECT, i};
    }
    button(a, 40, 214, 64, 52, "-5", 3, BAD, A_ADD, -5);
    button(a, 112, 214, 64, 52, "-1", 3, BAD, A_ADD, -1);
    button(a, 184, 214, 64, 52, "+1", 3, GOOD, A_ADD, 1);
    button(a, 256, 214, 64, 52, "+5", 3, GOOD, A_ADD, 5);
    snprintf(buf, sizeof buf, "%d PLAY", a->players);
    button(a, 82, 278, 96, 40, buf, 2, PANEL, A_PLAYERS, 0);
    if (a->confirm_reset) button(a, 186, 278, 92, 40, "SURE?", 2, BAD, A_DO_RESET, 0);
    else button(a, 186, 278, 92, 40, "CLEAR", 2, PANEL, A_ASK_RESET, 0);
}

void app_draw(app_t *a, uint16_t *fb) {
    static void (*const draw[])(app_t *) = {draw_home, draw_presets, draw_custom, draw_timer,
                                            draw_dice, draw_roll, draw_score};
    gfx_target(fb);
    gfx_fill(BG);
    a->button_count = 0;
    draw[a->screen](a);
}
