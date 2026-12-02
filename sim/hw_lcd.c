/*
 * LCD model: a 240x320 RGB565 framebuffer behind the same functions as the
 * course library (MyLab_lib), with the same checks.
 *
 * Behaviour copied from the library:
 * - lcd_set_pos() opens a write window; pixels are then streamed with
 *   Write_Data_U16(), left to right, top to bottom;
 * - x coordinates are passed as unsigned char (a negative x wraps around);
 * - a window outside the screen or with x0 > x1 / y0 > y1 makes the library
 *   printf an error and exit(1): the board stops. The simulator stops too;
 * - lcd_filled_rectangle() clamps negative coordinates to 0 and orders them;
 * - lcd_print() with any font_size other than BIGFONT uses the small font
 *   (8x12 cells). Glyphs here are a simple 5x7 font, not the course fonts.
 */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "sim.h"

uint16_t sim_fb[LCD_MAX_HEIGHT][LCD_MAX_WIDTH];

static struct {
    unsigned x0, y0, x1, y1;
    unsigned x, y;
} win;

enum { TAG_SETPOS = 1, TAG_PIXEL, TAG_CLEAR, TAG_TEXT };

void sim_lcd_reset(void)
{
    memset(sim_fb, 0, sizeof(sim_fb));
    memset(&win, 0, sizeof(win));
}

void init_lcd(void)
{
    sim_lcd_reset();
}

void lcd_set_pos(unsigned char x0, unsigned int y0, unsigned char x1, unsigned int y1)
{
    if (x1 > LCD_MAX_WIDTH - 1 || y1 >= LCD_MAX_HEIGHT || x0 > x1 || y0 > y1) {
        fprintf(stderr, "sim: [t=%u ms] Bad LCD coordinates (%u,%u,%u,%u): "
                "the course library prints this and calls exit(1), the board stops\n",
                sim_now(), x0, y0, x1, y1);
        exit(2);
    }
    win.x0 = win.x = x0;
    win.y0 = win.y = y0;
    win.x1 = x1;
    win.y1 = y1;

    uint32_t t[4] = { x0, y0, x1, y1 };
    sim_trace(TAG_SETPOS, t, sizeof(t));
}

void Write_Data_U16(unsigned int pixel)
{
    sim_fb[win.y][win.x] = (uint16_t)pixel;
    sim_trace(TAG_PIXEL, &pixel, sizeof(pixel));

    if (++win.x > win.x1) {
        win.x = win.x0;
        if (++win.y > win.y1)
            win.y = win.y0;
    }
}

void clear_screen(unsigned int color)
{
    for (int y = 0; y < LCD_MAX_HEIGHT; y++)
        for (int x = 0; x < LCD_MAX_WIDTH; x++)
            sim_fb[y][x] = (uint16_t)color;
    sim_trace(TAG_CLEAR, &color, sizeof(color));
}

void lcd_filled_rectangle(int x1, int y1, int x2, int y2, int color)
{
    int tmp;

    if (x1 < 0) x1 = 0;
    if (x2 < 0) x2 = 0;
    if (y1 < 0) y1 = 0;
    if (y2 < 0) y2 = 0;
    if (x1 > x2) { tmp = x1; x1 = x2; x2 = tmp; }
    if (y1 > y2) { tmp = y1; y1 = y2; y2 = tmp; }

    lcd_set_pos((unsigned char)x1, y1, (unsigned char)x2, y2);
    for (int i = 0; i < (x2 - x1 + 1) * (y2 - y1 + 1); i++)
        Write_Data_U16(color);
}

/* 5x7 glyphs (one byte per row, bit 4 = left column) for the game's texts;
 * drop = 2 for letters that go below the baseline */
static const struct { char c; int drop; uint8_t rows[7]; } font5x7[] = {
    { 'S', 0, { 0x0F, 0x10, 0x10, 0x0E, 0x01, 0x01, 0x1E } },
    { 'a', 0, { 0x00, 0x00, 0x0E, 0x01, 0x0F, 0x11, 0x0F } },
    { 'h', 0, { 0x10, 0x10, 0x16, 0x19, 0x11, 0x11, 0x11 } },
    { 'l', 0, { 0x0C, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0E } },
    { 'o', 0, { 0x00, 0x00, 0x0E, 0x11, 0x11, 0x11, 0x0E } },
    { 'p', 2, { 0x1E, 0x11, 0x11, 0x1E, 0x10, 0x10, 0x10 } },
    { 't', 0, { 0x08, 0x08, 0x1C, 0x08, 0x08, 0x09, 0x06 } },
    { 'y', 2, { 0x11, 0x11, 0x11, 0x0F, 0x01, 0x01, 0x0E } },
};
static const uint8_t glyph_unknown[7] = { 0x1F, 0x11, 0x11, 0x11, 0x11, 0x11, 0x1F };

static const uint8_t *glyph(char c, int *drop)
{
    *drop = 0;
    if (c == ' ')
        return NULL;
    for (size_t i = 0; i < sizeof(font5x7) / sizeof(font5x7[0]); i++)
        if (font5x7[i].c == c) {
            *drop = font5x7[i].drop;
            return font5x7[i].rows;
        }
    return glyph_unknown;
}

uint16_t lcd_print(int x, int y, int font_size, int color, int back_color, char *st, ...)
{
    char text[128];
    va_list ap;

    va_start(ap, st);
    vsnprintf(text, sizeof(text), st, ap);
    va_end(ap);

    int scale = (font_size == BIGFONT) ? 2 : 1;
    int cell_w = 8 * scale, cell_h = (font_size == BIGFONT) ? 16 : 12;
    int len = (int)strlen(text);

    if (x == 9999)                  /* right aligned */
        x = LCD_MAX_WIDTH - cell_w * len;
    else if (x == 9998)             /* centred */
        x = (LCD_MAX_WIDTH - cell_w * len) / 2;

    for (int i = 0; i < len; i++) {
        int cx = x + i * cell_w;
        int drop;
        const uint8_t *g = glyph(text[i], &drop);

        lcd_set_pos((unsigned char)cx, y, (unsigned char)(cx + cell_w - 1), y + cell_h - 1);
        for (int py = 0; py < cell_h; py++)
            for (int px = 0; px < cell_w; px++) {
                int gx = px / scale - 1, gy = py / scale - 2 - drop;
                bool on = g && gx >= 0 && gx < 5 && gy >= 0 && gy < 7 && (g[gy] >> (4 - gx)) & 1;
                Write_Data_U16(on ? color : back_color);
            }
    }
    sim_trace(TAG_TEXT, text, len);
    return len;
}
