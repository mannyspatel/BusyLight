#include "gfx.h"
#include <math.h>
#include <string.h>

static uint16_t *fb;

/* 5x7 glyphs, one byte per row, bit 4 = leftmost pixel. */
static const char CHARS[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ :+-/!";
static const uint8_t FONT[][7] = {
    {14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},{31,2,4,2,1,17,14},
    {2,6,10,18,31,2,2},{31,16,30,1,1,17,14},{6,8,16,30,17,17,14},{31,1,2,4,8,8,8},
    {14,17,17,14,17,17,14},{14,17,17,15,1,2,12},
    {14,17,17,31,17,17,17},{30,17,17,30,17,17,30},{14,17,16,16,16,17,14},{28,18,17,17,17,18,28},
    {31,16,16,30,16,16,31},{31,16,16,30,16,16,16},{14,17,16,23,17,17,15},{17,17,17,31,17,17,17},
    {14,4,4,4,4,4,14},{7,2,2,2,2,18,12},{17,18,20,24,20,18,17},{16,16,16,16,16,16,31},
    {17,27,21,21,17,17,17},{17,17,25,21,19,17,17},{14,17,17,17,17,17,14},{30,17,17,30,16,16,16},
    {14,17,17,17,21,18,13},{30,17,17,30,20,18,17},{15,16,16,14,1,1,30},{31,4,4,4,4,4,4},
    {17,17,17,17,17,17,14},{17,17,17,17,17,10,4},{17,17,17,21,21,21,10},{17,17,10,4,10,17,17},
    {17,17,17,10,4,4,4},{31,1,2,4,8,16,31},
    {0,0,0,0,0,0,0},{0,12,12,0,12,12,0},{0,4,4,31,4,4,0},{0,0,0,31,0,0,0},
    {0,1,2,4,8,16,0},{4,4,4,4,4,0,4},
};

void gfx_target(uint16_t *target) { fb = target; }

void gfx_rect(int x, int y, int w, int h, uint16_t color) {
    int x1 = x + w > SCREEN_W ? SCREEN_W : x + w;
    int y1 = y + h > SCREEN_H ? SCREEN_H : y + h;
    for (int j = y < 0 ? 0 : y; j < y1; j++)
        for (int i = x < 0 ? 0 : x; i < x1; i++)
            fb[j * SCREEN_W + i] = color;
}

void gfx_fill(uint16_t color) { gfx_rect(0, 0, SCREEN_W, SCREEN_H, color); }

void gfx_round_rect(int x, int y, int w, int h, int r, uint16_t color) {
    for (int j = 0; j < h; j++) {
        int dy = j < r ? r - j : (j >= h - r ? j - (h - r - 1) : 0);
        int inset = dy ? r - (int)sqrtf((float)(r * r - dy * dy)) : 0;
        gfx_rect(x + inset, y + j, w - 2 * inset, 1, color);
    }
}

void gfx_arc(int r_outer, int r_inner, int permille, uint16_t color) {
    float limit = permille * 6.2831853f / 1000.0f;
    int cx = SCREEN_W / 2, cy = SCREEN_H / 2;
    for (int y = cy - r_outer; y < cy + r_outer; y++) {
        for (int x = cx - r_outer; x < cx + r_outer; x++) {
            int dx = x - cx, dy = y - cy, d2 = dx * dx + dy * dy;
            if (d2 > r_outer * r_outer || d2 < r_inner * r_inner) continue;
            float a = atan2f((float)dx, (float)-dy);
            if (a < 0) a += 6.2831853f;
            if (a <= limit) gfx_rect(x, y, 1, 1, color);
        }
    }
}

void gfx_text(int cx, int cy, const char *s, int scale, uint16_t color) {
    int len = (int)strlen(s);
    int x = cx - (len * 6 - 1) * scale / 2, y = cy - 7 * scale / 2;
    for (int i = 0; i < len; i++, x += 6 * scale) {
        const char *p = strchr(CHARS, s[i]);
        if (!p) continue;
        const uint8_t *g = FONT[p - CHARS];
        for (int row = 0; row < 7; row++)
            for (int col = 0; col < 5; col++)
                if (g[row] & (16 >> col))
                    gfx_rect(x + col * scale, y + row * scale, scale, scale, color);
    }
}
