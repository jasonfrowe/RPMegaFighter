#include "menus.h"
#include "constants.h"
#include "bkgstars.h"
#include "explosions.h"
#include "highscore.h"
#include "input.h"
#include "music.h"
#include "player.h"
#include "random.h"
#include "sound.h"
#include "text.h"
#include <fcntl.h>
#include <rp6502.h>
#include "xram.h"
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

extern int16_t game_level;
extern int16_t game_score;
extern int16_t fighters_killed;
extern int16_t asteroids_destroyed;
extern int16_t powerups_collected;
extern void hide_all_sprites(void);

static uint8_t blink;

void next_frame(void)
{
    static uint8_t vsync_last;
    while (RIA.vsync == vsync_last);
    vsync_last = RIA.vsync;
    handle_input();
}

static void quit(void)
{
    stop_music();
    init_psg(); // which silences the rest
    exit(0);
}

static void sfx_move(void)
{
    play_sound(SFX_TYPE_PLAYER_FIRE, 660, PSG_WAVE_TRIANGLE, 0, 2, 2, 4);
}

static void sfx_choose(void)
{
    play_sound(SFX_TYPE_PLAYER_FIRE, 990, PSG_WAVE_TRIANGLE, 0, 4, 4, 3);
}

// ============================================================================
// LISTS TO CHOOSE FROM
// ============================================================================

typedef struct {
    Window *window;
    uint8_t y, w, step, count; // a line every `step` rows
    uint8_t back;
    const char *const *lines;
} Menu;

static uint8_t chosen;

static void draw_line(const Menu *m, uint8_t i)
{
    uint8_t y = m->y + i * m->step;
    uint8_t back = i == chosen ? COL_CHOSEN : m->back;
    text_fill(0, y, m->w, 1, back);
    draw_text(3, y, m->lines[i], i == chosen ? COL_WHITE : COL_GREY, back);
}

static void draw_menu(const Menu *m)
{
    chosen = 0;
    blink = 0;
    for (uint8_t i = 0; i < m->count; i++) draw_line(m, i);
}

static void choose(const Menu *m, uint8_t i)
{
    uint8_t before = chosen;
    if (i == before) return;
    use_window(m->window);
    chosen = i;
    blink = 0;
    draw_line(m, before);
    draw_line(m, chosen);
    sfx_move();
}

// True when the chosen line is wanted
static bool run_menu(const Menu *m)
{
    if (pressed & PRESS_UP) choose(m, chosen ? chosen - 1 : m->count - 1);
    if (pressed & PRESS_DOWN) choose(m, chosen + 1 < m->count ? chosen + 1 : 0);
    use_window(m->window);
    if (!(blink & 15)) draw_text(1, m->y + chosen * m->step, blink & 16 ? " " : GLYPH_ARROW_R, COL_YELLOW, COL_CHOSEN);
    blink++;
    if (!(pressed & (PRESS_FIRE | PRESS_PAUSE))) return false;
    sfx_choose();
    return true;
}

// ============================================================================
// THE TITLE
// ============================================================================

static const char *const title_lines[] = {"START", "CONTROLS", "QUIT"};
enum { TITLE_START, TITLE_CONTROLS, TITLE_QUIT };
// QUIT is there only if a launcher started us: without one, exit() stops a MiSTer, a Pocket, RetroArch or a web page for good
static Menu title = {&bar_window, 0, 12, 1, 3, COL_NONE, title_lines};

#define SIDE_COLS 17
#define SIDE_ROWS 11

static void load_rom_to_xram(const char *name, unsigned xaddr, unsigned total)
{
    int fd = open(name, O_RDONLY);
    if (fd < 0) return;
    while (total > 0) {
        unsigned n = total < 16384 ? total : 16384;
        read_xram(xaddr, n, fd);
        xaddr += n;
        total -= n;
    }
    close(fd);
}

static void clear_picture(void)
{
    RIA.addr0 = 0;
    RIA.step0 = 1;
    for (uint16_t i = PICTURE_SIZE / 8; i; i--) {
        RIA.rw0 = 0;
        RIA.rw0 = 0;
        RIA.rw0 = 0;
        RIA.rw0 = 0;
        RIA.rw0 = 0;
        RIA.rw0 = 0;
        RIA.rw0 = 0;
        RIA.rw0 = 0;
    }
}

static void draw_side(const char *heading)
{
    use_window(&panel_window);
    text_fill(0, 0, SIDE_COLS, 1, COL_HEADING);
    text_fill(0, 1, SIDE_COLS, SIDE_ROWS - 1, COL_PANEL);
    draw_text((SIDE_COLS - strlen(heading)) / 2, 0, heading, COL_YELLOW, COL_HEADING);
}

static void draw_high_scores(void)
{
    draw_side("HIGH SCORES");
    for (uint8_t i = 0; i < MAX_HIGH_SCORES; i++) {
        uint8_t color = i == 0 ? COL_YELLOW : i < 3 ? COL_WHITE : COL_GREY;
        if (i == 9) draw_char(1, 10, '1', COL_CYAN, COL_PANEL);
        draw_char(2, i + 1, '0' + (i + 1) % 10, COL_CYAN, COL_PANEL);
        draw_text(5, i + 1, high_scores[i].name, color, COL_PANEL);
        draw_number(11, i + 1, high_scores[i].score, 5, color, COL_PANEL);
    }
}

static void draw_controls(void)
{
    static const struct {
        uint8_t y;
        const char *what, *how;
    } lines[] = {
        {2, "STEER", "STICK"}, {3, "", "OR ARROWS"},
        {5, "FIRE", "A OR SPACE"}, {6, "SPREAD", "X OR C"},
        {8, "PAUSE", "START"}, {9, "", "OR ENTER"},
    };
    draw_side("CONTROLS");
    for (uint8_t i = 0; i < sizeof(lines) / sizeof(lines[0]); i++) {
        draw_text(1, lines[i].y, lines[i].what, COL_CYAN, COL_PANEL);
        draw_text(SIDE_COLS - 1 - strlen(lines[i].how), lines[i].y, lines[i].how, COL_WHITE, COL_PANEL);
    }
}

bool show_title(void)
{
    title.count = ria_attr_get(RIA_ATTR_LAUNCHER) > 0 ? 3 : TITLE_QUIT;
    hide_all_sprites();
    close_window(&bar_window);
    close_window(&panel_window);
    load_rom_to_xram("ROM:title_screen.bin", 0, PICTURE_SIZE);
    load_rom_to_xram("ROM:title_screen_pal.bin", PICTURE_PALETTE, 512);

    split_screen(&panel_window, TITLE_SPLIT);
    open_window(&panel_window, 176, 8, SIDE_COLS, SIDE_ROWS);
    draw_high_scores();
    open_window(&bar_window, 16, TITLE_SPLIT + 2, title.w, title.count);
    draw_menu(&title);

    start_title_music();
    swallow_buttons();

    uint16_t idle_frames = 0;
    bool demo = false;
    while (true) {
        next_frame();
        seed_counter++;
        cycle_rainbow();
        update_music();

        if (pressed) idle_frames = 0;
        else if (++idle_frames == DEMO_IDLE_FRAMES) {
            demo = true;
            break;
        }

        uint8_t before = chosen;
        if ((pressed & (PRESS_ESC | PRESS_BACK)) && title.count > TITLE_QUIT) choose(&title, TITLE_QUIT);
        bool wanted = run_menu(&title);
        if (chosen != before) {
            if (chosen == TITLE_CONTROLS) draw_controls();
            else if (before == TITLE_CONTROLS) draw_high_scores();
        }
        if (!wanted) continue;
        if (chosen == TITLE_QUIT) quit();
        if (chosen == TITLE_START) break;
    }

    stop_music();
    close_window(&bar_window);
    close_window(&panel_window);
    clear_picture();
    split_screen(&bar_window, 8);
    swallow_buttons();

    lfsr = seed_counter;
    if (lfsr == 0) lfsr = 0xACE1; // Seed must never be 0
    return demo;
}

// ============================================================================
// PAUSE
// ============================================================================

static const char *const pause_lines[] = {"RESUME", "TITLE SCREEN"};
enum { LINE_RESUME, LINE_TITLE };
static const Menu pause = {&panel_window, 3, 18, 2, 2, COL_PANEL, pause_lines};

// These are on the text's plane, and so in front of it. The game's next frame puts them back.
static void hide_big_sprites(void)
{
    xram0_struct_set(SPACECRAFT_CONFIG, mode4_asprite_t, y_pos_px, -100);
    for (uint8_t i = 0; i < COUNT_ASTEROID_L; i++) {
        unsigned ptr = ASTEROID_L_CONFIG + i * sizeof(mode4_asprite_t);
        xram0_struct_set(ptr, mode4_asprite_t, y_pos_px, -100);
    }
}

PauseAnswer show_pause(void)
{
    stop_music();
    hide_big_sprites();
    open_panel(pause.w, 8, "PAUSED", COL_YELLOW);
    draw_menu(&pause);
    while (true) {
        next_frame();
        // Start goes on, whatever is chosen. (Enter is Start too, but here it chooses)
        if ((pressed & (PRESS_ESC | PRESS_BACK | PRESS_PAUSE)) && !(pressed & PRESS_FIRE)) {
            chosen = LINE_RESUME;
            break;
        }
        if (run_menu(&pause)) break;
    }
    close_window(&panel_window);
    swallow_buttons();
    if (chosen == LINE_TITLE) return PAUSE_TITLE;
    if (player_is_dying) show_crash();
    start_gameplay_music();
    return PAUSE_RESUME;
}

// ============================================================================
// THE NEXT LEVEL
// ============================================================================

void show_level_up(void)
{
    hide_big_sprites();
    open_panel(20, 6, "LEVEL CLEARED", COL_GREEN);
    draw_text(4, 2, "NOW LEVEL", COL_GREY, COL_PANEL);
    draw_number(14, 2, game_level, 2, COL_WHITE, COL_PANEL);
    draw_text(5, 4, "PRESS FIRE", COL_WHITE, COL_PANEL);
    // The guns are likely to be going
    swallow_buttons();
    do {
        next_frame();
        update_music();
    } while (!(pressed & (PRESS_FIRE | PRESS_PAUSE)));
    sfx_choose();
    close_window(&panel_window);
    swallow_buttons();
}

// ============================================================================
// THE END
// ============================================================================

#define RESULTS_COLS 24
#define RESULTS_ROWS 14
#define NAME_X 9
#define NAME_Y 10

static char name[HIGH_SCORE_NAME_LEN + 1] = "AAA"; // stays for the next time
static uint8_t letter;

static void results_line(uint8_t y, const char *what, int16_t value, uint8_t digits, uint8_t color)
{
    draw_text(2, y, what, COL_GREY, COL_PANEL);
    draw_number(RESULTS_COLS - 2 - digits, y, value, digits, color, COL_PANEL);
}

static void results_frame(void)
{
    static uint8_t timer;
    next_frame();
    update_music();
    cycle_rainbow();
    draw_stars(1, 0);
    update_explosions();
    if ((++timer & 7) == 0) start_explosion(rand() % (SCREEN_WIDTH - 16), 12 + rand() % (SCREEN_HEIGHT - 28));
}

static void draw_name(void)
{
    for (uint8_t i = 0; i < HIGH_SCORE_NAME_LEN; i++) {
        bool lit = i == letter && !(blink & 16);
        draw_char(NAME_X + i * 2, NAME_Y, name[i], i == letter ? COL_WHITE : COL_GREY, lit ? COL_CHOSEN : COL_PANEL);
    }
}

static void enter_name(void)
{
    draw_text(4, 8, "NEW HIGH SCORE!", COL_RAINBOW, COL_PANEL);
    draw_text(3, 12, "UP/DOWN, THEN FIRE", COL_DIM, COL_PANEL);
    letter = 0;
    blink = 0;
    while (letter < HIGH_SCORE_NAME_LEN) {
        draw_name();
        blink++;
        results_frame();
        if (pressed) blink = 0;

        char *c = &name[letter];
        if (pressed & PRESS_UP) *c = *c == 'Z' ? 'A' : *c + 1;
        if (pressed & PRESS_DOWN) *c = *c == 'A' ? 'Z' : *c - 1;
        if ((pressed & (PRESS_LEFT | PRESS_BACK)) && letter) {
            letter--;
        } else if ((pressed & PRESS_RIGHT) && letter < HIGH_SCORE_NAME_LEN - 1) {
            letter++;
        } else if (pressed & (PRESS_FIRE | PRESS_PAUSE)) {
            sfx_choose();
            letter++;
        }
    }
    draw_name();
    text_fill(0, 12, RESULTS_COLS, 1, COL_PANEL);
}

void show_results(void)
{
    stop_music();
    hide_all_sprites();
    clear_picture();
    start_end_music();

    open_panel(RESULTS_COLS, RESULTS_ROWS, "GAME OVER", COL_RED);
    results_line(2, "SCORE", game_score, 5, COL_YELLOW);
    results_line(3, "LEVEL", game_level, 2, COL_WHITE);
    results_line(4, "FIGHTERS", fighters_killed, 4, COL_WHITE);
    results_line(5, "ASTEROIDS", asteroids_destroyed, 4, COL_WHITE);
    results_line(6, "POWER-UPS", powerups_collected, 4, COL_WHITE);

    swallow_buttons();
    int8_t place = check_high_score(game_score);
    if (place >= 0) {
        enter_name();
        insert_high_score(place, name, game_score);
    }

    draw_text(7, 12, "PRESS FIRE", COL_WHITE, COL_PANEL);
    // Back to the title by itself after 30 seconds
    for (uint16_t i = 0; i < 30 * 60; i++) {
        results_frame();
        if (pressed & (PRESS_FIRE | PRESS_PAUSE | PRESS_ESC)) break;
    }
    stop_music();
}

// ============================================================================
// OVER THE GAME
// ============================================================================

void show_crash(void)
{
    show_message(24, "YOU CRASHED!", COL_RED);
}

void show_demo_message(void)
{
    show_message(148, "DEMO - PRESS FIRE", COL_YELLOW);
}
