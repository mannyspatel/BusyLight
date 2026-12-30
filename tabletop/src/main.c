#include "app.h"
#include "board.h"
#include "gfx.h"

static uint16_t fb[SCREEN_W * SCREEN_H];
static app_t app;

int main(void) {
    board_init();
    app_init(&app, board_random);
    app_draw(&app, fb);
    board_flush(fb);

    bool was_down = false;
    uint32_t drawn = 0;
    for (;;) {
        uint32_t now = board_millis();
        int x, y;
        float ax, ay, az;
        screen_t screen = app.screen;
        timer_state_t timer = app.timer;
        bool dirty = false;

        app_tick(&app, now);
        bool down = board_touch(&x, &y);
        if (down && !was_down) { app_tap(&app, x, y, now); dirty = true; }
        was_down = down;
        if (board_accel(&ax, &ay, &az)) {
            uint32_t before = app.shake_block_ms;
            app_accel(&app, ax, ay, az, now);
            dirty |= app.shake_block_ms != before;
        }

        /* A running or ringing timer animates, so refresh it periodically. */
        dirty |= screen != app.screen || timer != app.timer;
        dirty |= app.screen == SCREEN_TIMER && now - drawn >= 200
                 && (app.timer == TIMER_RUNNING || app.timer == TIMER_DONE);
        if (dirty) { app_draw(&app, fb); board_flush(fb); drawn = now; }

        board_beep(app_alarm(&app) && (now / 400) % 2);
    }
}
