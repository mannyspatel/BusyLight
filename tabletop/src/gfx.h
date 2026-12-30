#ifndef GFX_H
#define GFX_H
#include <stdint.h>

#define SCREEN_W 360
#define SCREEN_H 360
#define RGB(r, g, b) ((uint16_t)((((r) & 0xF8) << 8) | (((g) & 0xFC) << 3) | ((b) >> 3)))

/* RGB565, row-major, SCREEN_W * SCREEN_H pixels. */
void gfx_target(uint16_t *fb);
void gfx_fill(uint16_t color);
void gfx_rect(int x, int y, int w, int h, uint16_t color);
void gfx_round_rect(int x, int y, int w, int h, int r, uint16_t color);
/* Ring from 12 o'clock, clockwise, covering permille/1000 of a turn. */
void gfx_arc(int r_outer, int r_inner, int permille, uint16_t color);
/* Text centred on (cx, cy). Supports 0-9, A-Z, space and : + - / ! */
void gfx_text(int cx, int cy, const char *s, int scale, uint16_t color);

#endif
