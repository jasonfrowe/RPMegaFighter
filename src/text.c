#include "text.h"
#include "constants.h"
#include <rp6502.h>
#include "xram.h"
#include <stdbool.h>
#include <string.h>

#define RGB(r, g, b) ((b) << 11 | (g) << 6 | 0x20 | (r))

static const uint16_t text_palette[16] = {
    0,              // COL_NONE
    RGB(2, 3, 9),   // COL_PANEL
    RGB(5, 9, 20),  // COL_HEADING
    RGB(23, 5, 3),  // COL_CHOSEN
    RGB(9, 12, 20), // COL_DIM
    RGB(18, 21, 26),
    RGB(31, 31, 31),
    RGB(31, 9, 7),
    RGB(10, 28, 11),
    RGB(31, 26, 6),
    RGB(9, 27, 31),
};

Window bar_window = {BAR_CONFIG, BAR_TEXT, 0};
Window panel_window = {PANEL_CONFIG, PANEL_TEXT, 0};
static Window *window = &panel_window;

void init_text(void)
{
    RIA.addr0 = TEXT_PALETTE;
    RIA.step0 = 1;
    for (uint8_t i = 0; i < 16; i++) {
        RIA.rw0 = text_palette[i] & 0xFF;
        RIA.rw0 = text_palette[i] >> 8;
    }
    close_window(&bar_window);
    close_window(&panel_window);
}

void split_screen(Window *upper, uint8_t line)
{
    Window *lower = upper == &bar_window ? &panel_window : &bar_window;
    xregn(1, 0, 1, 6, 1, 2, upper->config, 2, 0, line);
    xregn(1, 0, 1, 6, 1, 2, lower->config, 2, line, SCREEN_HEIGHT);
}

void use_window(Window *w)
{
    window = w;
}

void open_window(Window *w, int16_t x, int16_t y, uint8_t cols, uint8_t rows)
{
    // Out of sight until it's cleared
    close_window(w);
    use_window(w);
    w->cols = cols;
    text_fill(0, 0, cols, rows, COL_NONE);

    xram0_struct_set(w->config, mode1_config_t, x_wrap, false);
    xram0_struct_set(w->config, mode1_config_t, y_wrap, false);
    xram0_struct_set(w->config, mode1_config_t, x_pos_px, x);
    xram0_struct_set(w->config, mode1_config_t, width_chars, cols);
    xram0_struct_set(w->config, mode1_config_t, height_chars, rows);
    xram0_struct_set(w->config, mode1_config_t, xram_data_ptr, w->data);
    xram0_struct_set(w->config, mode1_config_t, xram_palette_ptr, TEXT_PALETTE);
    xram0_struct_set(w->config, mode1_config_t, xram_font_ptr, 0xFFFF);
    xram0_struct_set(w->config, mode1_config_t, y_pos_px, y);
}

void close_window(Window *w)
{
    xram0_struct_set(w->config, mode1_config_t, y_pos_px, SCREEN_HEIGHT);
}

static void text_at(uint8_t x, uint8_t y)
{
    RIA.addr0 = window->data + (y * window->cols + x) * 2;
    RIA.step0 = 1;
}

void text_fill(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t back)
{
    back <<= 4;
    for (; h; h--, y++) {
        text_at(x, y);
        for (uint8_t i = w; i; i--) {
            RIA.rw0 = ' ';
            RIA.rw0 = back;
        }
    }
}

void draw_char(uint8_t x, uint8_t y, uint8_t c, uint8_t color, uint8_t back)
{
    text_at(x, y);
    RIA.rw0 = c;
    RIA.rw0 = back << 4 | color;
}

void draw_text(uint8_t x, uint8_t y, const char *str, uint8_t color, uint8_t back)
{
    text_at(x, y);
    color |= back << 4;
    while (*str) {
        RIA.rw0 = *str++;
        RIA.rw0 = color;
    }
}

void draw_number(uint8_t x, uint8_t y, int16_t value, uint8_t digits, uint8_t color, uint8_t back)
{
    char str[6];
    str[digits] = 0;
    if (value < 0) value = 0;
    while (digits) {
        str[--digits] = '0' + value % 10;
        value /= 10;
    }
    draw_text(x, y, str, color, back);
}

static uint8_t centered(const char *str, uint8_t cols)
{
    return (cols - (uint8_t)strlen(str)) / 2;
}

void open_panel(uint8_t cols, uint8_t rows, const char *heading, uint8_t color)
{
    open_window(&panel_window, (SCREEN_WIDTH - cols * 8) / 2, (SCREEN_HEIGHT + 8 - rows * 8) / 2, cols, rows);
    text_fill(0, 0, cols, 1, COL_HEADING);
    text_fill(0, 1, cols, rows - 1, COL_PANEL);
    draw_text(centered(heading, cols), 0, heading, color, COL_HEADING);
}

void show_message(int16_t y, const char *str, uint8_t color)
{
    uint8_t cols = strlen(str) + 4;
    open_window(&panel_window, (SCREEN_WIDTH - cols * 8) / 2, y, cols, 3);
    text_fill(0, 0, cols, 3, COL_PANEL);
    draw_text(2, 1, str, color, COL_PANEL);
}

void cycle_rainbow(void)
{
    static uint16_t timer;
    if (++timer % 4) return;

    // The picture's palette is a rainbow from 32 on
    RIA.addr0 = PICTURE_PALETTE + (32 + timer / 4 % 224) * 2;
    RIA.step0 = 1;
    uint8_t low = RIA.rw0;
    uint8_t high = RIA.rw0;
    RIA.addr0 = TEXT_PALETTE + COL_RAINBOW * 2;
    RIA.rw0 = low;
    RIA.rw0 = high;
    RIA.addr0 = PICTURE_PALETTE + PICTURE_WORDS * 2;
    RIA.rw0 = low;
    RIA.rw0 = high;
}
