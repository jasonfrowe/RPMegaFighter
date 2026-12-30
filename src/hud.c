#include "hud.h"
#include "constants.h"
#include "text.h"
#include <stdbool.h>
#include <stdint.h>

extern int16_t game_score;
extern int16_t game_level;

#define BAR_CELLS 9
#define NEARLY_WON 80 // from here on a bar is red

// Where it all is
#define PLAYER_X 1
#define PLAYER_BAR_X 5
#define SCORE_X 15
#define LEVEL_X 22
#define ENEMY_BAR_X 26
#define ENEMY_X 36

static struct {
    int16_t player, enemy, score, level;
} shown;

// Half a character is a step. The enemy's grows from the right.
static void draw_bar(uint8_t x, int16_t points, uint8_t color, bool from_right)
{
    if (points > SCORE_TO_WIN) points = SCORE_TO_WIN;
    uint8_t halves = points * (BAR_CELLS * 2) / SCORE_TO_WIN;
    if (points >= NEARLY_WON) color = COL_RED;
    for (uint8_t i = 0; i < BAR_CELLS; i++) {
        uint8_t c = ' ';
        if (halves >= 2) {
            c = GLYPH_FULL;
            halves -= 2;
        } else if (halves) {
            c = from_right ? GLYPH_RIGHT_HALF : GLYPH_LEFT_HALF;
            halves = 0;
        }
        draw_char(from_right ? x + BAR_CELLS - 1 - i : x + i, 0, c, color, COL_HEADING);
    }
}

void show_hud(void)
{
    open_window(&bar_window, 0, 0, 40, 1);
    text_fill(0, 0, 40, 1, COL_PANEL);
    draw_char(LEVEL_X, 0, 'L', COL_GREY, COL_PANEL);
    shown.player = shown.enemy = shown.score = shown.level = -1;
    draw_hud();
}

void draw_hud(void)
{
    use_window(&bar_window);
    if (shown.player != player_score) {
        shown.player = player_score;
        draw_number(PLAYER_X, 0, player_score, 3, COL_CYAN, COL_PANEL);
        draw_bar(PLAYER_BAR_X, player_score, COL_CYAN, false);
    }
    if (shown.enemy != enemy_score) {
        shown.enemy = enemy_score;
        draw_number(ENEMY_X, 0, enemy_score, 3, COL_YELLOW, COL_PANEL);
        draw_bar(ENEMY_BAR_X, enemy_score, COL_YELLOW, true);
    }
    if (shown.score != game_score) {
        shown.score = game_score;
        draw_number(SCORE_X, 0, game_score, 5, COL_WHITE, COL_PANEL);
    }
    if (shown.level != game_level) {
        shown.level = game_level;
        draw_number(LEVEL_X + 1, 0, game_level, 2, COL_GREY, COL_PANEL);
    }
}
