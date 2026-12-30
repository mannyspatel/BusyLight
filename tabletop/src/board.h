/* What the app needs from the hardware. Not implemented yet: needs Waveshare's drivers. */
#ifndef BOARD_H
#define BOARD_H
#include <stdbool.h>
#include <stdint.h>

void board_init(void);
uint32_t board_millis(void);
uint32_t board_random(void);
/* True while a finger is down; coordinates in screen pixels. */
bool board_touch(int *x, int *y);
/* Acceleration in g. False if no new sample. */
bool board_accel(float *x, float *y, float *z);
/* Send a 360x360 RGB565 frame (native byte order) to the display. */
void board_flush(const uint16_t *fb);
void board_beep(bool on);

#endif
