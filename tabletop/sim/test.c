/* Host tests; also writes one .ppm per screen into the directory given as argv[1]. */
#include "app.h"
#include "gfx.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

static app_t a;
static uint16_t fb[SCREEN_W * SCREEN_H];
static uint32_t rng(void) { return ((uint32_t)rand() << 16) ^ (uint32_t)rand(); }

static void tap(int x, int y, uint32_t t) { app_draw(&a, fb); app_tap(&a, x, y, t); }
static void shake(uint32_t t) { for (int i = 0; i < 3; i++) app_accel(&a, 2.5f, 0, 0, t + i * 150); }

/* Every button must lie fully on the round display. */
static void check_round(void) {
    for (int i = 0; i < a.button_count; i++) {
        const button_t *b = &a.buttons[i];
        for (int c = 0; c < 4; c++) {
            /* 12 px corner radius: test the corner arcs' centres. */
            int x = (c & 1 ? b->x + b->w - 12 : b->x + 12) - 180;
            int y = (c & 2 ? b->y + b->h - 12 : b->y + 12) - 180;
            if (x * x + y * y > 168 * 168) {
                printf("screen %d button %d off the round display\n", a.screen, i);
                exit(1);
            }
        }
    }
}

static void shot(const char *dir, const char *name) {
    char path[512];
    app_draw(&a, fb);
    check_round();
    if (!dir) return;
    snprintf(path, sizeof path, "%s/%s.ppm", dir, name);
    FILE *f = fopen(path, "wb");
    assert(f);
    fprintf(f, "P6\n%d %d\n255\n", SCREEN_W, SCREEN_H);
    for (int i = 0; i < SCREEN_W * SCREEN_H; i++) {
        int x = i % SCREEN_W - 180, y = i / SCREEN_W - 180;
        uint16_t p = x * x + y * y <= 180 * 180 ? fb[i] : 0;
        fputc((p >> 11) << 3, f); fputc(((p >> 5) & 63) << 2, f); fputc((p & 31) << 3, f);
    }
    fclose(f);
}

int main(int argc, char **argv) {
    const char *dir = argc > 1 ? argv[1] : NULL;
    app_init(&a, rng);
    shot(dir, "1-home");

    tap(180, 110, 0); assert(a.screen == SCREEN_PRESETS);
    shot(dir, "2-presets");
    tap(100, 100, 0); assert(a.duration_ms == 60000 && a.timer == TIMER_READY);
    tap(180, 250, 1000); assert(a.timer == TIMER_RUNNING);
    app_tick(&a, 21000); assert(a.left_ms == 40000);
    shot(dir, "3-timer");
    app_accel(&a, 3, 0, 0, 22000); assert(a.timer == TIMER_RUNNING); /* one bump is ignored */
    shake(25000); assert(a.timer == TIMER_READY && a.left_ms == 60000);
    tap(180, 250, 30000); app_tick(&a, 90000); assert(app_alarm(&a) && a.left_ms == 0);
    shot(dir, "4-done");
    tap(180, 250, 90100); assert(!app_alarm(&a) && a.left_ms == 60000);

    /* clock wrap */
    a.last_ms = UINT32_MAX - 499; a.timer = TIMER_RUNNING; a.left_ms = 5000;
    app_tick(&a, 500); assert(a.left_ms == 4000);
    a.timer = TIMER_READY;

    a.screen = SCREEN_CUSTOM; shot(dir, "5-custom");
    tap(70, 120, 0); tap(250, 120, 0); tap(180, 300, 0);
    assert(a.screen == SCREEN_TIMER && a.duration_ms == 185000);

    a.screen = SCREEN_DICE; a.n6 = 2; a.n20 = 1; shot(dir, "6-dice");
    tap(180, 290, 0); assert(a.screen == SCREEN_ROLL);
    shot(dir, "7-roll");
    a.n6 = a.n20 = MAX_DICE;
    int seen6 = 0, seen20 = 0;
    for (int i = 0; i < 500; i++) {
        shake(100000 + i * 3000);
        int sum = 0;
        for (int d = 0; d < MAX_DICE; d++) {
            assert(a.roll6[d] >= 1 && a.roll6[d] <= 6 && a.roll20[d] >= 1 && a.roll20[d] <= 20);
            seen6 |= 1 << a.roll6[d]; seen20 |= 1 << a.roll20[d];
            sum += a.roll6[d] + a.roll20[d];
        }
        assert(sum == a.total);
    }
    assert(seen6 == 0x7E && seen20 == 0x1FFFFE);
    shot(dir, "8-roll-max");

    a.screen = SCREEN_SCORE;
    tap(280, 240, 0); tap(280, 240, 0); tap(220, 90, 0); tap(215, 240, 0);
    assert(a.score[0] == 10 && a.score[1] == 1);
    shake(9000000); assert(a.score[0] == 10);
    shot(dir, "9-score");
    tap(230, 300, 0); assert(a.score[0] == 10);
    tap(230, 300, 0); assert(a.score[0] == 0);
    a.players = MAX_PLAYERS; shot(dir, "10-score-6");

    puts("all tests passed");
    return 0;
}
