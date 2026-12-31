/*
 * RPMegaFighter - A port of Mega Super Fighter Challenge to the RP6502
 * Based on the Sega Genesis game by Jason Rowe
 * 
 * Platform: RP6502 Picocomputer
 * Graphics: VGA Mode 3 (320x180 bitmap) + Mode 4 (sprites)
 */

#include <rp6502.h>
#include "xram.h"
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>

#include "constants.h"
#include "definitions.h"
#include "random.h"
#include "graphics.h"
#include "highscore.h"
#include "hud.h"
#include "fighters.h"
#include "player.h"
#include "bullets.h"
#include "sbullets.h"
#include "sound.h"
#include "music.h"
#include "bkgstars.h"
#include "text.h"
#include "input.h"
#include "menus.h"
#include "powerup.h"
#include "bomber.h"
#include "asteroids.h"
#include "explosions.h"

// ============================================================================
// XRAM MEMORY CONFIGURATION ADDRESSES
// ============================================================================

unsigned BITMAP_CONFIG;         // Bitmap Config 
unsigned SPACECRAFT_CONFIG;     // Spacecraft Sprite Config - Affine 
unsigned EARTH_CONFIG;          // Earth Sprite Config - Standard 
unsigned ASTEROID_L_CONFIG;     //Asteroid L Sprite Config - Affine
unsigned STATION_CONFIG;        // Enemy station sprite config
unsigned BATTLE_CONFIG;         // Enemy battle station sprite config 
unsigned FIGHTER_CONFIG;        // Enemy fighter sprite config
unsigned EBULLET_CONFIG;        // Enemy bullet sprite config
unsigned BULLET_CONFIG;         // Player bullet sprite config
unsigned SBULLET_CONFIG;        // Super bullet sprite config
unsigned POWERUP_CONFIG;        // Powerup sprite config
unsigned BOMBER_CONFIG;         // Bomber Sprite (8x8)
unsigned ASTEROID_M_CONFIG;     // Asteroid M Config
unsigned ASTEROID_S_CONFIG;     // Asteroid S Config
unsigned EXPLOSION_CONFIG;      // Explosion sprite configs

// ============================================================================
// GAME STRUCTURES
// ============================================================================

// Fighter/Enemy structure  
typedef struct {
    int16_t x, y;           // Position
    int16_t vx, vy;         // Velocity
    int16_t vx_i, vy_i;     // Initial velocity (for randomization)
    int16_t vx_rem, vy_rem; // Velocity remainder
    int16_t status;         // 0 = dead, 1+ = alive (various states)
    int16_t dx, dy;         // Delta position for scrolling
    int16_t frame;          // Animation frame
    int16_t lx1, ly1;       // Line draw positions (for tractor beam effect)
    int16_t lx2, ly2;
} Fighter;

// ============================================================================
// GLOBAL GAME STATE
// ============================================================================

// Player state - now in player.c module
extern int16_t player_x, player_y;
extern int16_t player_vx_applied, player_vy_applied;

// Scrolling
int16_t scroll_dx = 0;
int16_t scroll_dy = 0;

// Earth background sprite
int16_t earth_x = 0;
int16_t earth_y = 0;

// Scores and game state
int16_t player_score = 0;
int16_t enemy_score = 0;
int16_t game_score = 0;     // Skill-based score
int16_t game_level = 1;
uint16_t game_frame = 0;    // Frame counter (0-59)

// Game statistics
int16_t fighters_killed = 0;
int16_t asteroids_destroyed = 0;
int16_t powerups_collected = 0;

//Asteroid functions
extern void init_asteroids(void);
extern void update_asteroids(void);
extern void spawn_asteroid_wave(int level);

//Explosion functions
extern void init_explosions(void);
extern void update_explosions(void);

// ============================================================================
// GRAPHICS INITIALIZATION
// ============================================================================
static void init_graphics(void) 
{
    // Set up bitmap configuration for background (VGA Mode 3)
    BITMAP_CONFIG = VGA_CONFIG_START;
    
    // Set 320x180 canvas
    xregn(1, 0, 0, 1, 2);
    
    // Configure bitmap parameters
    xram0_struct_set(BITMAP_CONFIG, mode3_config_t, x_pos_px, 0);
    xram0_struct_set(BITMAP_CONFIG, mode3_config_t, y_pos_px, 0);
    xram0_struct_set(BITMAP_CONFIG, mode3_config_t, width_px, 320);
    xram0_struct_set(BITMAP_CONFIG, mode3_config_t, height_px, 180);
    xram0_struct_set(BITMAP_CONFIG, mode3_config_t, xram_data_ptr, 0);
    xram0_struct_set(BITMAP_CONFIG, mode3_config_t, xram_palette_ptr, 0xF000); // 0xFFFF);
    
    // Enable Mode 3 bitmap (4-bit color)
    xregn(1, 0, 1, 4, 3, 3, BITMAP_CONFIG, 1);
    
    // Set up player spacecraft sprite (VGA Mode 4 - affine sprite with rotation)
    SPACECRAFT_CONFIG = BITMAP_CONFIG + sizeof(mode3_config_t);
    
    // Initialize rotation transform matrix (identity at rotation 0)
    int16_t initial_rotation = get_player_rotation();
    xram0_struct_set(SPACECRAFT_CONFIG, mode4_asprite_t, transform[0],  cos_fix[initial_rotation]);
    xram0_struct_set(SPACECRAFT_CONFIG, mode4_asprite_t, transform[1], -sin_fix[initial_rotation]);
    xram0_struct_set(SPACECRAFT_CONFIG, mode4_asprite_t, transform[2],  t2_fix4[initial_rotation]);
    xram0_struct_set(SPACECRAFT_CONFIG, mode4_asprite_t, transform[3],  sin_fix[initial_rotation]);
    xram0_struct_set(SPACECRAFT_CONFIG, mode4_asprite_t, transform[4],  cos_fix[initial_rotation]);
    xram0_struct_set(SPACECRAFT_CONFIG, mode4_asprite_t, transform[5],  t2_fix4[SHIP_ROTATION_MAX - initial_rotation + 1]);
    
    // Set sprite position and properties
    xram0_struct_set(SPACECRAFT_CONFIG, mode4_asprite_t, x_pos_px, -100); //player_x);
    xram0_struct_set(SPACECRAFT_CONFIG, mode4_asprite_t, y_pos_px, -100); //player_y);
    xram0_struct_set(SPACECRAFT_CONFIG, mode4_asprite_t, xram_sprite_ptr, SPACESHIP_DATA);
    xram0_struct_set(SPACECRAFT_CONFIG, mode4_asprite_t, log_size, 3);  // 8x8 sprite (2^3)
    xram0_struct_set(SPACECRAFT_CONFIG, mode4_asprite_t, has_opacity_metadata, false);

    // Set up Asteroid L sprite (VGA Mode 4 - affine sprite)
    ASTEROID_L_CONFIG = SPACECRAFT_CONFIG + sizeof(mode4_asprite_t);

    for (uint8_t i = 0; i < COUNT_ASTEROID_L; i++) {
        unsigned ptr = ASTEROID_L_CONFIG + i * sizeof(mode4_asprite_t);

        // Set identity transform with proper centering for 16x16 sprite
        // For no rotation: cos=256 (1.0), sin=0, offsets center the 16x16 sprite
        xram0_struct_set(ptr, mode4_asprite_t, transform[0], 0x0100);  // cos = 1.0
        xram0_struct_set(ptr, mode4_asprite_t, transform[1], 0);  // -sin = 0
        xram0_struct_set(ptr, mode4_asprite_t, transform[2], 0);  //
        xram0_struct_set(ptr, mode4_asprite_t, transform[3], 0);  // sin = 0
        xram0_struct_set(ptr, mode4_asprite_t, transform[4], 0x0100);  // cos = 1.0
        xram0_struct_set(ptr, mode4_asprite_t, transform[5], 0);  // 

        // Set sprite position and properties
        xram0_struct_set(ptr, mode4_asprite_t, x_pos_px, -100); // Start offscreen
        xram0_struct_set(ptr, mode4_asprite_t, y_pos_px, -100);
        xram0_struct_set(ptr, mode4_asprite_t, xram_sprite_ptr, ASTEROID_L_DATA);
        xram0_struct_set(ptr, mode4_asprite_t, log_size, 5);  // 32x32 sprite (2^5)
        xram0_struct_set(ptr, mode4_asprite_t, has_opacity_metadata, false);
    }

    // Set up Earth background sprite (VGA Mode 4 - regular sprite)
    EARTH_CONFIG = ASTEROID_L_CONFIG + COUNT_ASTEROID_L * sizeof(mode4_asprite_t);
    
    // Initialize Earth sprite centered on screen
    earth_x = SCREEN_WIDTH / 2;
    earth_y = SCREEN_HEIGHT / 2;
    
    xram0_struct_set(EARTH_CONFIG, mode4_sprite_t, x_pos_px, earth_x);
    xram0_struct_set(EARTH_CONFIG, mode4_sprite_t, y_pos_px, earth_y);
    xram0_struct_set(EARTH_CONFIG, mode4_sprite_t, xram_sprite_ptr, EARTH_DATA);
    xram0_struct_set(EARTH_CONFIG, mode4_sprite_t, log_size, 5);  // 32x32 sprite (2^5)
    xram0_struct_set(EARTH_CONFIG, mode4_sprite_t, has_opacity_metadata, false);

    // Set up fighter sprites (VGA Mode 4 - regular sprites)
    FIGHTER_CONFIG = EARTH_CONFIG +  sizeof(mode4_sprite_t);

    for (uint8_t i = 0; i < MAX_FIGHTERS; i++) {
        unsigned ptr = FIGHTER_CONFIG + i * sizeof(mode4_sprite_t);
        
        // Initialize sprite configuration
        xram0_struct_set(ptr, mode4_sprite_t, x_pos_px, -100);  // Start offscreen
        xram0_struct_set(ptr, mode4_sprite_t, y_pos_px, -100);
        xram0_struct_set(ptr, mode4_sprite_t, xram_sprite_ptr, FIGHTER_DATA);
        xram0_struct_set(ptr, mode4_sprite_t, log_size, 2);  // 4x4 sprite (2^2)
        xram0_struct_set(ptr, mode4_sprite_t, has_opacity_metadata, false);
    }
    
    // Set up enemy bullet sprites (VGA Mode 4 - regular sprites)
    EBULLET_CONFIG = FIGHTER_CONFIG + MAX_FIGHTERS * sizeof(mode4_sprite_t);
    
    for (uint8_t i = 0; i < MAX_EBULLETS; i++) {
        unsigned ptr = EBULLET_CONFIG + i * sizeof(mode4_sprite_t);
        
        // Initialize sprite configuration  
        xram0_struct_set(ptr, mode4_sprite_t, x_pos_px, -100);  // Start offscreen
        xram0_struct_set(ptr, mode4_sprite_t, y_pos_px, -100);
        xram0_struct_set(ptr, mode4_sprite_t, xram_sprite_ptr, EBULLET_DATA);
        xram0_struct_set(ptr, mode4_sprite_t, log_size, 1);  // 2x2 sprite (2^1)
        xram0_struct_set(ptr, mode4_sprite_t, has_opacity_metadata, false);  // Match fighter config
    }
    
    // Set up player bullet sprites (VGA Mode 4 - regular sprites)
    BULLET_CONFIG = EBULLET_CONFIG + MAX_EBULLETS * sizeof(mode4_sprite_t);
    
    for (uint8_t i = 0; i < MAX_BULLETS; i++) {
        unsigned ptr = BULLET_CONFIG + i * sizeof(mode4_sprite_t);
        
        // Initialize sprite configuration  
        xram0_struct_set(ptr, mode4_sprite_t, x_pos_px, -100);  // Start offscreen
        xram0_struct_set(ptr, mode4_sprite_t, y_pos_px, -100);
        xram0_struct_set(ptr, mode4_sprite_t, xram_sprite_ptr, BULLET_DATA);
        xram0_struct_set(ptr, mode4_sprite_t, log_size, 1);  // 2x2 sprite (2^1)
        xram0_struct_set(ptr, mode4_sprite_t, has_opacity_metadata, false);
    }
    
    // Set up super bullet sprites (VGA Mode 4 - regular sprites)
    SBULLET_CONFIG = BULLET_CONFIG + MAX_BULLETS * sizeof(mode4_sprite_t);
    
    for (uint8_t i = 0; i < MAX_SBULLETS; i++) {
        unsigned ptr = SBULLET_CONFIG + i * sizeof(mode4_sprite_t);
        
        // Initialize sprite configuration  
        xram0_struct_set(ptr, mode4_sprite_t, x_pos_px, -100);  // Start offscreen
        xram0_struct_set(ptr, mode4_sprite_t, y_pos_px, -100);
        xram0_struct_set(ptr, mode4_sprite_t, xram_sprite_ptr, SBULLET_DATA);
        xram0_struct_set(ptr, mode4_sprite_t, log_size, 2);  // 4x4 sprite (2^2)
        xram0_struct_set(ptr, mode4_sprite_t, has_opacity_metadata, false);
    }

    // Initialize power-up sprite (VGA Mode 4 - regular sprite)
    POWERUP_CONFIG = SBULLET_CONFIG + MAX_SBULLETS * sizeof(mode4_sprite_t);
    xram0_struct_set(POWERUP_CONFIG, mode4_sprite_t, x_pos_px, -100);  // Start offscreen
    xram0_struct_set(POWERUP_CONFIG, mode4_sprite_t, y_pos_px, -100);
    xram0_struct_set(POWERUP_CONFIG, mode4_sprite_t, xram_sprite_ptr, POWERUP_DATA);
    xram0_struct_set(POWERUP_CONFIG, mode4_sprite_t, log_size, 3);  // 8x8 sprite (2^3)
    xram0_struct_set(POWERUP_CONFIG, mode4_sprite_t, has_opacity_metadata, false);

    BOMBER_CONFIG = POWERUP_CONFIG + sizeof(mode4_sprite_t);
    xram0_struct_set(BOMBER_CONFIG, mode4_sprite_t, x_pos_px, -100);  // Start offscreen
    xram0_struct_set(BOMBER_CONFIG, mode4_sprite_t, y_pos_px, -100);
    xram0_struct_set(BOMBER_CONFIG, mode4_sprite_t, xram_sprite_ptr, BOMBER_DATA);
    xram0_struct_set(BOMBER_CONFIG, mode4_sprite_t, log_size, 3);  // 8x8 sprite (2^3)
    xram0_struct_set(BOMBER_CONFIG, mode4_sprite_t, has_opacity_metadata, false);

    ASTEROID_M_CONFIG = BOMBER_CONFIG + sizeof(mode4_sprite_t);
    for (uint8_t i = 0; i < COUNT_ASTEROID_M; i++) {
        unsigned ptr = ASTEROID_M_CONFIG + i * sizeof(mode4_sprite_t);
        xram0_struct_set(ptr, mode4_sprite_t, x_pos_px, -100);  // Start offscreen
        xram0_struct_set(ptr, mode4_sprite_t, y_pos_px, -100);
        xram0_struct_set(ptr, mode4_sprite_t, xram_sprite_ptr, ASTEROID_M_DATA);
        xram0_struct_set(ptr, mode4_sprite_t, log_size, 4);  // 16x16 sprite (2^4)
        xram0_struct_set(ptr, mode4_sprite_t, has_opacity_metadata, false);
    }
        
    ASTEROID_S_CONFIG = ASTEROID_M_CONFIG + COUNT_ASTEROID_M * sizeof(mode4_sprite_t);
    for (uint8_t i = 0; i < COUNT_ASTEROID_S; i++) {
        unsigned ptr = ASTEROID_S_CONFIG + i * sizeof(mode4_sprite_t);
        xram0_struct_set(ptr, mode4_sprite_t, x_pos_px, -100);  // Start offscreen
        xram0_struct_set(ptr, mode4_sprite_t, y_pos_px, -100);
        xram0_struct_set(ptr, mode4_sprite_t, xram_sprite_ptr, ASTEROID_S_DATA);
        xram0_struct_set(ptr, mode4_sprite_t, log_size, 3);  // 8x8 sprite (2^3)
        xram0_struct_set(ptr, mode4_sprite_t, has_opacity_metadata, false);
    }

    EXPLOSION_CONFIG = ASTEROID_S_CONFIG + COUNT_ASTEROID_S * sizeof(mode4_sprite_t);
    for (uint8_t i = 0; i < MAX_EXPLOSIONS; i++) {
        unsigned ptr = EXPLOSION_CONFIG + i * sizeof(mode4_sprite_t);
        xram0_struct_set(ptr, mode4_sprite_t, x_pos_px, -100);  // Start offscreen
        xram0_struct_set(ptr, mode4_sprite_t, y_pos_px, -100);
        xram0_struct_set(ptr, mode4_sprite_t, xram_sprite_ptr, EXPLOSION_DATA);
        xram0_struct_set(ptr, mode4_sprite_t, log_size, 4);  // 16x16 sprite (2^4)
        xram0_struct_set(ptr, mode4_sprite_t, has_opacity_metadata, false);
    }

    // The sprites end where the text begins
    _Static_assert(VGA_CONFIG_START + sizeof(mode3_config_t) + (1 + COUNT_ASTEROID_L) * sizeof(mode4_asprite_t)
        + (1 + MAX_FIGHTERS + MAX_EBULLETS + MAX_BULLETS + MAX_SBULLETS + 2 + COUNT_ASTEROID_M + COUNT_ASTEROID_S + MAX_EXPLOSIONS)
        * sizeof(mode4_sprite_t) <= BAR_CONFIG, "XRAM");

    // Enable sprite modes:
    // Then enable affine sprites (player) - 1 sprite at SPACECRAFT_CONFIG
    xregn(1, 0, 1, 7, 4, 1, SPACECRAFT_CONFIG, 1 + COUNT_ASTEROID_L, 2, 10, 180);
    // First enable Earth sprite (background layer)
    xregn(1, 0, 1, 5, 4, 0, EARTH_CONFIG, 1, 0);
    // Finally enable regular sprites (fighters + ebullets + bullets + sbullets + power ups + bomber + 2 x asteroids) - all regular sprites in one call
    xregn(1, 0, 1, 5, 4, 0, FIGHTER_CONFIG, MAX_FIGHTERS + MAX_EBULLETS + MAX_BULLETS + 
        MAX_SBULLETS + 2 + COUNT_ASTEROID_M + COUNT_ASTEROID_S + MAX_EXPLOSIONS, 1);



    // xregn(1, 0, 1, 6, 
    //   3, BITMAP_CONFIG, 
    //   4, SPACECRAFT_CONFIG, 
    //   4, EARTH_CONFIG
    // );

    // The text is in front of all this
    init_text();

    // The bitmap is cleared when the title makes room for the game
}

/**
 * Initialize game state
 */
static void init_game(void)
{
    // Reset scores
    player_score = 0;
    enemy_score = 0;
    game_score = 0;
    game_level = 1;
    game_frame = 0;
    reset_fighter_difficulty();  // Reset fighter difficulty to initial values
    reset_music_tempo();  // Reset music tempo to default
    

    fighters_killed = 0;
    asteroids_destroyed = 0;
    powerups_collected = 0;

    // Reset player position and state
    init_player();
    
    // Initialize entity pools
    init_bullets();
    init_sbullets();
    init_fighters();
    init_asteroids();
    init_stars();
    init_explosions();

    // Reset Earth position
    earth_x = SCREEN_WIDTH / 2;
    earth_y = SCREEN_HEIGHT / 2;

    // Reset power-up state
    powerup.active = false;
    powerup.timer = 0;
    // If not already, move power-up sprite offscreen
    xram0_struct_set(POWERUP_CONFIG, mode4_sprite_t, x_pos_px, -100);
    xram0_struct_set(POWERUP_CONFIG, mode4_sprite_t, y_pos_px, -100);
}

// ============================================================================
// RENDERING
// ============================================================================
void render_game(void)
{
    // Draw scrolling star background
    draw_stars(scroll_dx, scroll_dy);
    
    // Update Earth sprite position based on scrolling with wrapping
    earth_x -= scroll_dx;
    earth_y -= scroll_dy;
    
    xram0_struct_set(EARTH_CONFIG, mode4_sprite_t, x_pos_px, earth_x);
    xram0_struct_set(EARTH_CONFIG, mode4_sprite_t, y_pos_px, earth_y);
    
    // Update fighter sprite positions
    render_fighters();
    
    // Bullets are drawn in update_bullets() and update_ebullets()
    
    // Update player sprite on screen. Blown up, there's none.
    if (!player_is_dying) update_player_sprite();

    // Update power-up sprite if active
    render_powerup();

}

void hide_all_sprites(void)
{
    // 1. Hide Player
    xram0_struct_set(SPACECRAFT_CONFIG, mode4_asprite_t, y_pos_px, -100);

    // 2. Hide Special Objects
    xram0_struct_set(POWERUP_CONFIG, mode4_sprite_t, y_pos_px, -100);
    xram0_struct_set(BOMBER_CONFIG, mode4_sprite_t, y_pos_px, -100);
    // xram0_struct_set(MARKER_CONFIG, mode4_sprite_t, y_pos_px, -100);

    // 3. Hide Swarms
    // (We reuse the helpers you likely wrote for show_game_over, 
    //  or we manually loop if those don't exist)
    
    move_fighters_offscreen();
    move_ebullets_offscreen();
    move_sbullets_offscreen();
    move_asteroids_offscreen();

    // 4. Hide Player Bullets (Manual loop just in case)
    size_t sprite_size = sizeof(mode4_sprite_t);
    for (uint8_t i = 0; i < MAX_BULLETS; i++) {
        unsigned ptr = BULLET_CONFIG + (i * sprite_size);
        xram0_struct_set(ptr, mode4_sprite_t, y_pos_px, -100);
    }

    // Reset Earth position
    earth_x = SCREEN_WIDTH / 2;
    earth_y = SCREEN_HEIGHT / 2;

    init_explosions();

}

// ============================================================================
// MAIN GAME LOOP
// ============================================================================

static bool demo_mode_active = false;
static uint16_t demo_frames = 0;

// The title's music and the game's are not the same, so the game starts its own.
static void enter_game(void)
{
    init_game();
    show_hud();
    demo_frames = 0;
    if (demo_mode_active) show_demo_message();
    start_gameplay_music();
}

static void update_game(void)
{
    update_music();

    // Update cooldown timers
    decrement_bullet_cooldown();
    decrement_ebullet_cooldown();

    // Enemy bullet system
    fire_ebullet();

    // The guns, which never stop in the demo
    if (!player_is_dying && (is_action_pressed(0, ACTION_FIRE) || demo_mode_active)) {
        fire_bullet();
    }
    if (!player_is_dying && (is_action_pressed(0, ACTION_SUPER_FIRE) || demo_mode_active)) {
        fire_sbullet(get_player_rotation());
    }

    // Update game logic
    update_player(demo_mode_active);
    update_fighters();
    update_bullets();
    update_sbullets();
    update_ebullets();

    // spawn_bomber(game_level);
    // update_bomber();  // New bomber update

    spawn_asteroid_wave(game_level);
    update_asteroids();

    update_explosions();

    if (!demo_mode_active) {
        check_player_asteroid_collision(player_x, player_y);
    }

    update_powerup();

    render_game();
    draw_hud();

    game_frame++;
    if (game_frame >= 60) {
        game_frame = 0;
    }
}

static void next_level(void)
{
    game_level++;

    // Increase difficulty by reducing enemy bullet cooldown
    increase_fighter_difficulty();
    increase_music_tempo();
    draw_hud();
    show_level_up();

    player_score = 0;
    enemy_score = 0;
    draw_hud();
}

static bool left_game; // for the title, from the pause

// Until the game is over, or the demo
static void run_game(void)
{
    left_game = false;
    while (true) {
        next_frame();

        if (demo_mode_active) {
            if (pressed || ++demo_frames >= DEMO_DURATION_FRAMES) return;
        } else if (pressed & (PRESS_PAUSE | PRESS_ESC)) {
            if (show_pause() == PAUSE_TITLE) {
                left_game = true;
                return;
            }
        }

        update_game();
        if (demo_mode_active) continue;

        if (player_score >= SCORE_TO_WIN) next_level();
        if (enemy_score >= SCORE_TO_WIN) return;
    }
}

int main(void)
{
    // Initialize systems (one time only)
    init_graphics();
    init_psg();
    init_music();
    load_high_scores();

    xregn(0, 0, 0, 1, KEYBOARD_INPUT);
    xregn(0, 0, 2, 1, GAMEPAD_INPUT);
    init_input_system();

#ifdef INPUT_TEST
    init_input_system_test();
#endif

    while (true) {
        demo_mode_active = show_title();
        enter_game();
        run_game();
        stop_music();
        // Whoever leaves goes straight to the title, unless there's a high score to sign
        if (!demo_mode_active && (!left_game || check_high_score(game_score) >= 0)) show_results();
    }
}
