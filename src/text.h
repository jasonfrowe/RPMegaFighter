#ifndef TEXT_H
#define TEXT_H

#include <stdint.h>

/**
 * text.h - Text in windows, 8x8 a character, over everything else
 *
 * There's little XRAM left beside the bitmap, so there's no text for the whole screen: there are two windows. The bar is the
 * line at the top in the game, and the menu on the title. The panel is for all that comes and goes.
 */

typedef struct {
    uint16_t config, data; // in XRAM
    uint8_t cols;          // as it's open now
} Window;

extern Window bar_window;   // 40 characters at most
extern Window panel_window; // 352 at most

// The colours (text.c has the palette)
enum {
    COL_NONE,    // see-through
    COL_PANEL,   // back of the panels
    COL_HEADING, // back of a panel's heading
    COL_CHOSEN,  // back of the chosen line in a menu
    COL_DIM,
    COL_GREY,
    COL_WHITE,
    COL_RED,
    COL_GREEN,
    COL_YELLOW,
    COL_CYAN,
    COL_RAINBOW = 15, // cycle_rainbow() changes it
};

// CP437
#define GLYPH_ARROW_R   "\x10"
#define GLYPH_FULL      0xDB
#define GLYPH_LEFT_HALF 0xDD
#define GLYPH_RIGHT_HALF 0xDE

void init_text(void);

// A line of the screen can show one window only: above `line` it's `upper`, and below it's the other
void split_screen(Window *upper, uint8_t line);

// All text goes to the window that was last opened or used. x and y are in pixels, and only these two.
void open_window(Window *w, int16_t x, int16_t y, uint8_t cols, uint8_t rows);
void close_window(Window *w);
void use_window(Window *w);

void text_fill(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t back);
void draw_char(uint8_t x, uint8_t y, uint8_t c, uint8_t color, uint8_t back);
void draw_text(uint8_t x, uint8_t y, const char *str, uint8_t color, uint8_t back);
void draw_number(uint8_t x, uint8_t y, int16_t value, uint8_t digits, uint8_t color, uint8_t back);

// The panel in the middle of the screen, with a heading, and a single line of text near the top or the bottom
void open_panel(uint8_t cols, uint8_t rows, const char *heading, uint8_t color);
void show_message(int16_t y, const char *str, uint8_t color);

// Once a frame. On the title it changes the picture's words too.
void cycle_rainbow(void);

#endif // TEXT_H
